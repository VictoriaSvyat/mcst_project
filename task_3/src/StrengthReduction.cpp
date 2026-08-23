/*
Loop Strength Reduction заменяет более дорогую операцию внутри цикла на более дешевую:

for (int i = 0; i < n; ++i) {
    x = i * 4;
}
Заменим x = i * 4 на x_next = x + 4

Алгоритм:
1) Найти цикл
2) Найти базовую индуктивную переменную
3) Определить ее шаг
4) Найти MUL или SHL с постоянным множителем
5) Создать новую индуктивную переменную
6) Заменить исходное вычисление
*/

#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"
#include "llvm/Support/raw_ostream.h"

// информация о циклах
#include "llvm/Analysis/LoopInfo.h"

// классы LLVM инструкций
#include "llvm/IR/Instructions.h"

// константы
#include "llvm/IR/Constants.h"

#include "llvm/ADT/APInt.h"

#include <vector>
#include <utility>

using namespace llvm;

namespace {

struct StrengthReduction : PassInfoMixin<StrengthReduction> {
    static bool isRequired() {
        return true;
    }

	// функция для шага 1, чтобы собрать все циклы, включая вложенные
	void collectLoops(Loop *L, std::vector<Loop *> &Loops) {
	    Loops.push_back(L);

	    for (Loop *SubLoop : L->getSubLoops()) {
	        collectLoops(SubLoop, Loops);
	    }
	}

	
	// 5) выполняем Strength Reduction
	// уже найдены:
	// Phi - базовая индуктивная переменная
	// step - ее шаг
	// Mul - инструкция i * Const или i << Const
	// factor - константа для MUL или 2^Const для SHL
	bool reduceStrength(Loop *L, PHINode *Phi, ConstantInt *step,  BinaryOperator *Mul, ConstantInt *factor) {
	    BasicBlock *Preheader = L->getLoopPreheader();
	    BasicBlock *Latch = L->getLoopLatch();
	
	    if (!Preheader || !Latch)
	        return false;

		// берем начальное значение индуктивной переменной
	    Value *start_value = Phi->getIncomingValueForBlock(Preheader);
	
	    if (!start_value)
	        return false;
	
	    Value *initial_value = nullptr;
		// если начальное значение - константа, то вычисляем результат
	    if (ConstantInt *start = dyn_cast<ConstantInt>(start_value)) {
	
	        initial_value = ConstantInt::get(Phi->getContext(), start->getValue() * factor->getValue());
	    } else {
	    // если начальное значение неизвестно, то вычисляем перед циклом
	        initial_value = BinaryOperator::CreateMul(start_value, factor, "sr.init", Preheader->getTerminator()->getIterator());
	    }
	
	    BasicBlock *Header = L->getHeader();
		// создаем новую индуктивную переменную
	    PHINode *ReducedPhi = PHINode::Create(Phi->getType(), 2,"sr", Header->getFirstInsertionPt());
		// первое значение PHI из Preheader
	    ReducedPhi->addIncoming(initial_value, Preheader);
		// вычисляем шаг новой индуктивной переменной
	    ConstantInt *new_step = ConstantInt::get(Phi->getContext(), step->getValue() * factor->getValue());
		// делаем обновление новой индуктивной переменной в Latch
	    BinaryOperator *Next = BinaryOperator::CreateAdd(ReducedPhi, new_step, "sr.next", Latch->getTerminator()->getIterator());
		// второе значение PHI для следующей итерации
	    ReducedPhi->addIncoming(Next, Latch);
		// заменяем старое выражение
	    Mul->replaceAllUsesWith(ReducedPhi);
	    Mul->eraseFromParent();
	
	    return true;
	}

	
	
    PreservedAnalyses run(Function &Func, FunctionAnalysisManager &AnalysisManager) {
		bool Changed = false;
		
        errs() << "\nFunction: " << Func.getName() << "\n";

		// 1) получаем информацию о циклах
		LoopInfo &LI = AnalysisManager.getResult<LoopAnalysis>(Func);
		
		// обходим все циклы
		std::vector<Loop *> Loops;
		// собираем все циклы, включая вложенные
		for (Loop *L : LI) {
		    collectLoops(L, Loops);
		}
		
		for (Loop *L : Loops) {
		    // находим header
		    BasicBlock *Header = L->getHeader();
		    // находим latch - блок, из которого идет обратное ребро
			BasicBlock *Latch = L->getLoopLatch();		
				
		    errs() << "Loop header: ";
		    Header->printAsOperand(errs(), false);
		    errs() << "\n";

		    // рассматриваем циклы только с одним latch
		    if (!Latch)
		        continue;


			// 2) ищем базовую индуктивную переменную
			// в SSA базовая индуктивная переменная выглядит так: %i = phi [ start, %preheader], [ %i.next, %latch ]

			std::vector<PHINode *> Phis;
		    // начинаем обход инструкций Header и рассматриваем его PHI - узлы
		    for (auto &Inst : *Header) {
		        PHINode *Phi = dyn_cast<PHINode>(&Inst); // возвращает указатель, если PHI узел и nullptr - если нет
		        // PHI стоит в начале базового блока, после того, как встретили первую инструкцию не PHI, дальше PHI уже не будет
		        if (!Phi)
		            break;
				Phis.push_back(Phi);
			}
			
			for (PHINode *Phi : Phis) {
		        // получаем значение, которое пришло из latch
		        // %i = phi [ start, %preheader], [ %i.next, %latch ]
		        // BackValue будет равно %next
		        Value *BackValue = Phi->getIncomingValueForBlock(Latch);

		        // пробуем интерпретировать как бинарную операцию
		        BinaryOperator *Update = dyn_cast<BinaryOperator>(BackValue);

				if (!Update)
				    continue;
				    
				ConstantInt *step = nullptr;  

				// 1 случай: 
				// i.next = i + C
				// или
				// i.next = C + i
				if (Update->getOpcode() == Instruction::Add) {

					// 3) ищем шаг индуктивной переменной
					// нужно проверить, что один из операндов ADD - сам PHI
				    Value *step_value = nullptr;
				
				    if (Update->getOperand(0) == Phi)
				        step_value = Update->getOperand(1);
				    else if (Update->getOperand(1) == Phi)
				        step_value = Update->getOperand(0);
				    else
				        continue;
					// поддерживается только постоянный шаг
				    step = dyn_cast<ConstantInt>(step_value);
				}
				// 2 случай: 
				// i.next = i - C
				else if (Update->getOpcode() == Instruction::Sub) {
				
				    if (Update->getOperand(0) != Phi)
				        continue;
				
				    ConstantInt *value = dyn_cast<ConstantInt>(Update->getOperand(1));
				
				    if (!value)
				        continue;
				
				    step = ConstantInt::get(Phi->getContext(),-value->getValue());
				}
				else {
				    continue;
				}
				
				if (!step)
				    continue;
		
		        // нашли базовую индуктивную переменную
		        errs() << "Induction variable: ";
		        Phi->printAsOperand(errs(), false);
		        errs() << "\n";

				// нашли постоянный шаг
		        errs() << "Step: "  << step->getSExtValue()  << "\n";


				// 4) ищем умножение или сдвиг индуктивной переменной на константу
		        std::vector<std::pair<BinaryOperator *, ConstantInt *>> Candidates; // вектор найденных инструкций

		        // обходим все базовые блоки, которые входят в текущий цикл
		        for (BasicBlock *LoopBB : L->blocks()) {
		        	// обходим все инструкции внутри блока
		            for (auto &LoopInst : *LoopBB) {

		        		// ищем MUL или SHL
		                BinaryOperator *Mul = dyn_cast<BinaryOperator>(&LoopInst);
		                if (!Mul)
		                    continue;

		                ConstantInt *factor = nullptr; // константа - множитель

						// рассматриваем случай умножения
						// i * C
						// и
						// C * i
		        		if (Mul->getOpcode() == Instruction::Mul) {
		        			// i * C
			                if (Mul->getOperand(0) == Phi)
			                    factor = dyn_cast<ConstantInt>(Mul->getOperand(1));
			                // C * i
			                else if (Mul->getOperand(1) == Phi)
			                    factor = dyn_cast<ConstantInt>(Mul->getOperand(0));

			            // рассматриваем случай сдвига влево
						} else if (Mul->getOpcode() == Instruction::Shl) {
						
						    if (Mul->getOperand(0) != Phi)
						        continue;
							// величина сдвига
						    ConstantInt *Shift = dyn_cast<ConstantInt>(Mul->getOperand(1));
						    if (!Shift)
						        continue;
							// численное значение сдвига
						    uint64_t shift_value = Shift->getZExtValue();
							// разрядность индуктивной переменной
						    unsigned bit_width = Phi->getType()->getIntegerBitWidth();
							// сдвиг не должен быть больше или равен разрядности типа
						    if (shift_value >= bit_width)
						        continue;
							// вычисляем множитель
						    APInt factor_value(bit_width, 1);
						    factor_value <<= shift_value;
							// константа с найденным множителем
						    factor = ConstantInt::get(Phi->getContext(),factor_value);
						    
						} else {
						    continue;
						}
		     			
		                if (!factor)
		                    continue;

						// не делать оптимизацию для множителей -1, 0, 1
						if (factor->isZero() || factor->isOne() || factor->isMinusOne())
						    continue;

						// проверяем, что результат Mul используется только внутри текущего цикла
						bool UsesInsideLoop = true;

						// обходим все инструкции, которые использует результат Mul
						for (User *U : Mul->users()) {
						    Instruction *UseInst = dyn_cast<Instruction>(U);

							// если использование не внутри текущего цикла, пока не оптимизируем
						    if (!UseInst || !L->contains(UseInst)) {
						        UsesInsideLoop = false;
						        break;
						    }
						}
						// использование за пределами цикла - пропускаем
						if (!UsesInsideLoop)
						    continue;


						
		     			// кандидаты для Strength reduction 
		                errs() << "Strength reduction candidate: ";
		                Mul->printAsOperand(errs(), false);
		                errs() << "\n";
		        
		                errs() << "Factor: " << factor->getSExtValue() << "\n";
		                Candidates.push_back({Mul, factor});
		            }
		        }


		       for (auto &Candidate : Candidates) {
		        
		            BinaryOperator *Mul = Candidate.first;
		        
		            ConstantInt *factor = Candidate.second;
		        
		            if (reduceStrength(L, Phi, step, Mul, factor)) {
		                Changed = true;
		            }
		        } 

		        
		    }
		}

        if (Changed)
            return PreservedAnalyses::none();
        
        return PreservedAnalyses::all();
    }
};

}

bool CallBackForPipelineParser(
    StringRef Name,
    FunctionPassManager &FPM,
    ArrayRef<PassBuilder::PipelineElement>) {

    if (Name == "StrengthReduction") {
        FPM.addPass(StrengthReduction());
        return true;
    }

    return false;
}

void CallBackForPassBuilder(PassBuilder &PB) {
    PB.registerPipelineParsingCallback(&CallBackForPipelineParser);
}

PassPluginLibraryInfo
getStrengthReductionPluginInfo(void) {

    uint32_t APIversion = LLVM_PLUGIN_API_VERSION;
    const char *PluginName = "StrengthReduction";
    const char *PluginVersion = LLVM_VERSION_STRING;

    PassPluginLibraryInfo info =
    {
        APIversion,
        PluginName,
        PluginVersion,
        CallBackForPassBuilder
    };

    return info;
}

extern "C" LLVM_ATTRIBUTE_WEAK ::llvm::PassPluginLibraryInfo
llvmGetPassPluginInfo() {
    return getStrengthReductionPluginInfo();
}

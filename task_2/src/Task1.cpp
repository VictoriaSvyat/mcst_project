#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"
#include "llvm/Support/raw_ostream.h"

#include "llvm/ADT/DenseMap.h"
#include <vector>
#include <set>

using namespace llvm;

namespace {

enum class Color {
    White,
    Gray,
    Black
};

struct Task1 : PassInfoMixin<Task1> {
	static bool isRequired() {
		return true;
	}

	//build DFS and postorder
	void DFS(BasicBlock *BB,  DenseMap<BasicBlock *, Color> &Colors, std::vector<BasicBlock *> &PostOrder,
			 std::set<std::pair<BasicBlock *, BasicBlock *>> &BackEdges) {
		//the block is being processed
	    Colors[BB] = Color::Gray;
		//get the terminator and visit all successors
	    Instruction *TInst = BB->getTerminator();
	    for (unsigned i = 0; i < TInst->getNumSuccessors(); ++i) {
	        BasicBlock *Succ = TInst->getSuccessor(i);
            if (Colors[Succ] == Color::White) {
                DFS(Succ, Colors, PostOrder, BackEdges);
            }
            else if (Colors[Succ] == Color::Gray) {
            	//an edge to a gray block is a back edge
                BackEdges.insert({BB, Succ});
            }
	    }
	    //the block is processed
	    Colors[BB] = Color::Black;
	    PostOrder.push_back(BB);
	}

    PreservedAnalyses run(Function &Func, FunctionAnalysisManager &AnalysisManager) {
    	//print function name
        outs() << "\nFunction " << Func.getName() << "():\n";

        DenseMap<BasicBlock *, unsigned> BlockID;
        DenseMap<BasicBlock *, Color> Colors;

        //assign ids add initialise colours
        unsigned id = 0;
        for (auto &BB : Func) {
            BlockID[&BB] = id++;
            Colors[&BB] = Color::White;
        }

        //store DFS results
        std::vector<BasicBlock *> PostOrder;
        std::set<std::pair<BasicBlock *, BasicBlock *>> BackEdges;
        
		DFS(&Func.getEntryBlock(), Colors, PostOrder, BackEdges);

		//print reverse postorder
		outs() << "RPO: ";
		unsigned rpo_id = 0;
		for (auto i = PostOrder.rbegin(); i!= PostOrder.rend(); ++i) {
			outs() << rpo_id << ":BB" << BlockID[*i] << " ";
			++rpo_id;
		}
		outs() << "\n";

		//print back edges
		if (!BackEdges.empty()) {
			outs() << "Back edges: ";
			
			for (auto &Edge : BackEdges) {
				outs() << "BB" << BlockID[Edge.first] << "->BB" << BlockID[Edge.second] << " ";
			}
			outs() << "\n";	
		}
		
        return PreservedAnalyses::all();
    }
};

}

bool CallBackForPipelineParser(
    StringRef Name,
    FunctionPassManager &FPM,
    ArrayRef<PassBuilder::PipelineElement>) {

    if (Name == "Task1") {
        FPM.addPass(Task1());
        return true;
    }

    return false;
}

void CallBackForPassBuilder(PassBuilder &PB) {
    PB.registerPipelineParsingCallback( &CallBackForPipelineParser);
}

PassPluginLibraryInfo 
getTask1PluginInfo( void) {
    uint32_t     APIversion =  LLVM_PLUGIN_API_VERSION;
    const char *PluginName =  "Task1";
    const char *PluginVersion =  LLVM_VERSION_STRING;
    
    PassPluginLibraryInfo info = 
    { 
        APIversion, 
	    PluginName, 
	    PluginVersion, 
	    CallBackForPassBuilder
    };

  return (info);
}


extern "C" LLVM_ATTRIBUTE_WEAK ::llvm::PassPluginLibraryInfo
llvmGetPassPluginInfo() {
  return (getTask1PluginInfo());
}

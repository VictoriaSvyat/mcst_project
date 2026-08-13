#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"
#include "llvm/Support/raw_ostream.h"

#include <map>
#include <string>

using namespace llvm;

namespace {

struct Task2 : PassInfoMixin<Task2> {
	static bool isRequired() {
	    return true;
	}

    PreservedAnalyses run(Function &Func, FunctionAnalysisManager &AnalysisManager) {
    	//print function name
        outs() << "\nFunction " << Func.getName() << "():\n";

		//store the number of instructions for each opcode
		std::map<std::string, unsigned> OpcodeCount;

		//visit all blocks and instructions
		for (auto &BB : Func) {
		    for (auto &Inst : BB) {
		    	//get the instruction opcode name
		        const char *opcode_name = Inst.getOpcodeName();
		        //the counter for this opcode name
		        ++OpcodeCount[opcode_name];
		    }
		}
		//print opcode statistics
		for (auto &item : OpcodeCount) {
		    outs() << "\t" << item.first << ": " << item.second << "\n";
		}
        
        return PreservedAnalyses::all();
    }
};

}

bool CallBackForPipelineParser(
    StringRef Name,
    FunctionPassManager &FPM,
    ArrayRef<PassBuilder::PipelineElement>) {

    if (Name == "Task2") {
        FPM.addPass(Task2());
        return true;
    }

    return false;
}

void CallBackForPassBuilder(PassBuilder &PB) {
    PB.registerPipelineParsingCallback( &CallBackForPipelineParser);
}

PassPluginLibraryInfo 
getTask2PluginInfo( void) {
    uint32_t     APIversion =  LLVM_PLUGIN_API_VERSION;
    const char *PluginName =  "Task2";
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
  return (getTask2PluginInfo());
}

#include "Engine.h"

#include <unordered_set>

void** vTable = nullptr;

using tProcessEvent = void(*)(UObject*, UFunction*, void*);
tProcessEvent oProcessEvent = nullptr;

std::unordered_set<SDK::UFunction*> MultitoolFuncCache;
//SDK::UFunction* BaseMultitoolFunc = nullptr;
static bool IsMultitoolUseTimeFunc(SDK::UFunction* Function)
{
	if (MultitoolFuncCache.count(Function))
	{
		return true;
	}	

	if (Function->GetName() != "GetMultitoolUseTime")
	{
		return false;
	}

	/*if (!BaseMultitoolFunc)
	{
		SDK::UClass* IfaceClass = SDK::UObject::FindClassFast("CanUseMultitoolOn");
		if (IfaceClass)
			BaseMultitoolFunc = IfaceClass->GetFunction("CanUseMultitoolOn", "GetMultitoolUseTime");
	}*/

	MultitoolFuncCache.insert(Function);
	return true;
}

static void hkProcessEvent(UObject* Object, UFunction* Function, void* Params)
{
	oProcessEvent(Object, Function, Params);

	if (IsMultitoolUseTimeFunc(Function))
	{
		struct GetMultitoolUseTime_Params { float ReturnValue; };
		reinterpret_cast<GetMultitoolUseTime_Params*>(Params)->ReturnValue = 0.1f;
		return;
	}

	if (CVars.Debug)
	{
		printf("Function Index: %d", Function->Index);
		const std::string FuncName = Function->GetName();
		const std::string ObjName = Object->GetName();

		bool bFunctionPass =
			TextVars.DebugFunctionNameMustInclude.empty() ||
			FuncName.find(TextVars.DebugFunctionNameMustInclude) != std::string::npos;

		bool bObjectPass =
			TextVars.DebugFunctionObjectMustInclude.empty() ||
			ObjName.find(TextVars.DebugFunctionObjectMustInclude) != std::string::npos;

		if (bFunctionPass && bObjectPass && !CVars.SaveDebugToFile)
		{
			printf(
				"Function: %s\nClass: %s\nObject: %s\n\n",
				FuncName.c_str(),
				Object->Class->GetName().c_str(),
				ObjName.c_str()
			);
		}
		if (bFunctionPass && bObjectPass && CVars.SaveDebugToFile)
		{
			std::ofstream debugFile("ProcessEventLog.txt", std::ios::app);
			if (debugFile.is_open())
			{
				debugFile << "Function: " << FuncName << "\n";
				debugFile << "Class: " << Object->Class->GetName() << "\n";
				debugFile << "Object: " << ObjName << "\n\n";
				debugFile.close();
			}
		}
	}

	// Call original
	//oProcessEvent(Object, Function, Params);
}

bool Hooks::HookProcessEvent()
{
	void* ProcessEventAddr = reinterpret_cast<void*>(InSDKUtils::GetImageBase() + Offsets::ProcessEvent);

	if (MH_CreateHook(ProcessEventAddr, &hkProcessEvent, reinterpret_cast<void**>(&oProcessEvent)) != MH_OK)
	{
		return false;
	}

	if (MH_EnableHook(ProcessEventAddr) != MH_OK)
	{
		return false;
	}	

	return true;
}

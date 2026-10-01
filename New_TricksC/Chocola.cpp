#include "pch.h"

//Chocola follows Cream once Team Rose story is completed, also runs as a custom task.
//We can re use Cheese's code for simplicity.
class TObjChocola : public TaskObject
{
public:
	TObjChocola();
	~TObjChocola() override;

	void Exec() override;
	void Disp() override;

	C_COLLI ccl{};
	OBJ_MoveOnGround objMove{};
	signed __int8 playerno = -1;
	signed __int8 animno = 0;
	signed __int8 disp_event = 0;
	signed __int16 mode = 0;
	signed __int16 timer_Attack = 0;
	RwV3d pos_Target{};
	RwV3d pos{};
	sAngle ang{};
	float spd = 0.0f;
	float dist_Target = 0.0f;
	float nframe = 0.0f;
	RwV3d pos_shadow{};
	sRealAngle3 ang_shadow{};
	PL_NODE_PARAMETER head{};
	PARTICLE_TASK* pPtcl_SFA[8]{};
};

static_assert(offsetof(TObjChocola, ccl) == 0x28, "TObjChocola members must start right after TObject");

RpHAnimHierarchy* pHAH_Chocola = nullptr;
RtAnimAnimation* pHAA_List_Chocola[7] = { nullptr };
RpClump* TObjChocolaPclump[2] = { nullptr };
RwTexDictionary* ChocolaTexDictionary = nullptr;

void TObjChocolaSetAnimation(int result, TObjChocola* a2)
{
	const int8_t animNo = a2->animno;

	if (animNo != result)
	{
		if (pHAA_List_Chocola[animNo])
		{
			a2->animno = result;
			RtAnimInterpolatorSetCurrentAnim(pHAH_Chocola->currentAnim, pHAA_List_Chocola[(char)result]);
			RtAnimInterpolatorSetCurrentTime(pHAH_Chocola->currentAnim, 0.0f);
			a2->nframe = 0.0f;
		}
	}
}

void TObjChocolaGetTargetPositionToChaseHer(TObjChocola* chocola)
{
	auto pno = chocola->playerno;
	if (pno != -1)
	{
		auto Cream = playerTop[pno];
		if (Cream)
		{
			chocola->pos_Target = Cream->position;
			chocola->pos_Target.y += 10.0f;
		}
	}
}


TObjChocola::TObjChocola() : TaskObject(TL_03, "TObjChocola")
{
	COLLIFv(&ccl);
	ObjMoveOnGroundFv(&objMove);
}


TObjChocola::~TObjChocola()
{
	printf("Deleted Chocola\n");

	for (uint16_t i = 0; i < LengthOfArray(pHAA_List_Chocola); i++)
	{
		if (pHAA_List_Chocola[i])
		{
			RtAnimAnimationDestroy(pHAA_List_Chocola[i]);
			pHAA_List_Chocola[i] = nullptr;
		}
	}

	for (uint16_t i = 0; i < LengthOfArray(TObjChocolaPclump); i++)
	{
		if (TObjChocolaPclump[i])
		{
			RpClumpDestroy(TObjChocolaPclump[i]);
			TObjChocolaPclump[i] = nullptr;
		}
	}

	pHAH_Chocola = nullptr;

	if (ChocolaTexDictionary)
	{
		RwTexDictionaryDestroy(ChocolaTexDictionary);
		ChocolaTexDictionary = nullptr;
	}

	COLLI_::Destructor(&ccl);
}


void TObjChocola::Disp()
{
	if (playerno == -1)
		return;

	auto p = playerTop[playerno];
	if (p)
	{
		if (p->mode == 999 || p->charMode == CHAR_MODE_Inactive)
			return;
	}

	for (uint8_t i = 0; i < 2; i++)
	{
		if (TObjChocolaPclump[i])
			RPClumpRender(TObjChocolaPclump[i]);
	}
}


void TObjChocola::Exec()
{
	if (!playerTop[0])
		return;

	TObjPlayer* p = nullptr;


	if (playerno == -1)
	{
		for (uint8_t i = 0; i < PMax; i++)
		{
			p = playerTop[i];

			if (p && p->characterKind == Char_Cream)
			{
				PrintMessage("Chocola Exec: Cream Found\n");
				playerno = i;
				auto cclCharID = GetTeamCharacterIdFromCCLCharacterId(playerTop[(char)i]->C_COLLI_.character_id);
				ccl.character_id = GetTeamCharacterIdFromCCLCharacterId(cclCharID);
				RpClumpForAllAtomics(
					TObjChocolaPclump[1],
					(RpAtomicCallBack)plCallbackRpAtomicToSetRenderCallbackToUseLight,
					(void*)playerno);
				RpClumpForAllAtomics(
					TObjChocolaPclump[0],
					(RpAtomicCallBack)plCallbackRpAtomicToSetRenderCallbackToUseLight,
					(void*)playerno);

				break;
			}
		}


		if (playerno == -1)
			return;
	}

	p = playerTop[playerno];

	if (!p)
		return;



	if (p->mode == 999 || p->charMode == CHAR_MODE_Inactive)
		return;


	switch (p->mm.reqaction)
	{
	case 1u:
	case 2u:
	case 3u:
	case 43u:
	case 44u:
		if (mode != 5)
		{
			mode = 5;
			timer_Attack = 60;
			TObjChocolaSetAnimation(3, this);
		}
		break;
	case 31u:
	case 32u:
		if (mode != 3)
		{
			mode = 3;
			TObjChocolaSetAnimation(0, this);
		}
		break;
	case 46u:
	case 47u:
		if (mode != 4)
		{
			mode = 4;
			timer_Attack = 0;
			TObjChocolaSetAnimation(6, this);
		}
		break;
	default:

		if (mode >= 3 && mode <= 4)
		{
			mode = 1;
			TObjChocolaSetAnimation(0, this);
		}
		break;
	}

	this->pos = this->ccl.pos;

	switch (mode)
	{
	case 0:
		TObjChocolaGetTargetPositionToChaseHer(this);

		if (!TObjCheeseCalcRotationAndSpeedToReach((TObjCheese*)this))
		{
			TObjChocolaSetAnimation(1, this);
		}
		else
		{
			mode++;
		}
		break;
	case 1:
		TObjChocolaGetTargetPositionToChaseHer(this);
		if (TObjCheeseCalcPosSomething((TObjCheese*)this))
		{
			mode = 0;
			TObjChocolaSetAnimation(1, this);
		}
		else
		{
			TObjChocolaSetAnimation(0, this);
		}
		break;
	case 2:

		break;
	case 3:

		break;
	case 4:
		pos = p->position;
		pos_Target = p->position;
		ang = p->ang;
		break;
	case 5:

		if (--timer_Attack < 0)
		{
			mode = 0;
			TObjChocolaSetAnimation(1, this);
		}
		break;
	}

	if (pHAH_Chocola)
	{
		float nframePrev = this->nframe;
		if (animno == 4)
		{
			this->nframe++;
			if (this->nframe >= 30.0f)
				TObjChocolaSetAnimation(5, this);
		}
		else if (animno == 6)
		{
			float nframePlus05 = nframePrev + 0.5f;
			this->nframe = nframePlus05;
			if (nframePlus05 >= 155.0f)
				this->nframe = 105.0f;
		}
		else
		{
			this->nframe = nframePrev + 1.0f;
		}
		float timea = nframe * 0.016f;
		RtAnimInterpolatorSetCurrentTime(pHAH_Chocola->currentAnim, timea);
		RpHAnimHierarchyUpdateMatrices(pHAH_Chocola);
	}


	if (TObjChocolaPclump[0])
	{
		auto frameMdl = (RwFrame*)TObjChocolaPclump[0]->object.parent;

		float Cos = 1.0f - (sine[-(ang.y) & 0xffff]);
		float Sin = (sine[-(ang.y) - 0x4000u & 0xffff]);

		RwMatrixRotateOneMinusCosineSine(&frameMdl->modelling, &AxisY, Cos, Sin, rwCOMBINEREPLACE);
		RwV3d offset = { 5.0f, 0.0f, 0.0f };
		RwFrameTranslate(frameMdl, &offset, rwCOMBINEPRECONCAT);
		RwFrameTranslate(frameMdl, &pos, rwCOMBINEPOSTCONCAT);
	}

	PLNodeSetParameter(&head);

	if (TObjChocolaPclump[1])  // Chao ball head
	{
		auto v35 = (RwFrame*)TObjChocolaPclump[1]->object.parent;
		memcpy(&v35->modelling, &this->head.matrix, sizeof(v35->modelling));
		RwFrameTranslate((RwFrame*)v35, &ChaoBallOffset, rwCOMBINEPRECONCAT);
		RwFrameUpdateObjects((RwFrame*)v35);
	}
	if (p->mode == 43 || animno == 6)
	{
		this->pos_shadow = this->head.pos;
	}
	else
	{
		this->pos_shadow = this->pos;
	}

	if (p->mode != 43)
	{
		auto cclInfo = this->ccl.info;
		if (mode == 2)
		{
			cclInfo->damage = cclInfo->damage & 0xFE | 2;
			this->ccl.strength = 15;
		}
		else
		{
			cclInfo->damage &= 0xFCu;
		}

		if (mode == 3)
		{
			this->ccl.pos = this->pos;
			this->ccl.angle = this->ang;
		}
		else
		{
			C_COLLIEntry(&this->ccl, &this->pos, &this->ang);
		}
	}
}


void LoadChocola()
{
	if (isTeamRoseFinished() == false)
		return;

	PrintMessage("Init Chocola Custom Task..\n");


	for (uint8_t i = 0; i < PMax; i++)
	{
		auto P = playerTop[i];
		if (P)
		{
			if (P->characterKind == Char_Cream && (P->mode != 999))
			{
				PrintMessage("Found Cream, execution of the task will continue\n");
				break;
			}
		}

		if (i >= PMax)
			return;
	}

	TObjChocola* chocolaPtr = new TObjChocola();

	for (uint8_t i = 0; i < 7; i++)
		pHAA_List_Chocola[i] = 0;

	auto oneFileMem = (ONEFILE*)RwEngineInstance->memoryFuncs.rwmalloc(92);

	if (oneFileMem)
	{
		if (OneFileCtor((char*)"playmodel/chocola.one", oneFileMem, 1))
		{
			PrintMessage("Successfully Loaded One File Chocola.\n");
		}
	}

	void* BufferData = RwEngineInstance->memoryFuncs.rwmalloc(0x19000);
	if (!ChocolaTexDictionary) //skip if already loaded
	{
		//3 is texID
		ChocolaTexDictionary = OneFileLoadTextureDictionary(3, BufferData, oneFileMem);
	}

	if (ChocolaTexDictionary)
	{
		int a3 = 6;
		RwTexDictionaryForAllTextures(ChocolaTexDictionary, objCallbackChangeTextureFilterMode, &a3);
		RwTexDictionarySetCurrent(ChocolaTexDictionary);
	}

	//load model
	TObjChocolaPclump[0] = OneFileLoadClump(2, BufferData, oneFileMem); //model
	TObjChocolaPclump[1] = OneFileLoadClump(4, BufferData, oneFileMem); //ball

	for (uint8_t i = 0; i < 7; ++i)
	{
		uint8_t indexOneFile = i + 5; //anim start at index 5 in the one file (originally 3 but +2 is needed due to how the index code work)
		auto v22 = OneFileLoadHAnimation(indexOneFile, (void*)BufferData, oneFileMem);
		pHAA_List_Chocola[i] = v22;
		auto v23 = v22->interpInfo->typeID;
		if (v23 != 2 && v23 == 1)
		{
			auto v24 = RtCompressedKeyConvertFromStdKey(v22);
			RtAnimAnimationDestroy(pHAA_List_Chocola[i]);
			pHAA_List_Chocola[i] = v24;
		}
	}


	if (BufferData)
		RwEngineInstance->memoryFuncs.rwfree((void*)BufferData);

	ReleaseOneFile(oneFileMem);
	RwEngineInstance->memoryFuncs.rwfree(oneFileMem);

	if (TObjChocolaPclump[0])
	{
		if (!pHAH_Chocola)
		{
			auto v28 = &TObjChocolaPclump[0]->object.parent;
			auto anim = RpHAnimFrameGetHierarchy((RwFrame*)TObjChocolaPclump[0]->object.parent);
			if (!anim)
			{
				RwFrameForAllChildren((RwFrame*)*v28, GetChildFrameHierarchy, &anim);
			}

			pHAH_Chocola = anim;
		}

		if (pHAH_Chocola)
		{
			RpClumpForAllAtomics(TObjChocolaPclump[0], SetHierarchyForSkinAtomic, pHAH_Chocola);
			pHAH_Chocola->flags |= 0x3000u;
			RtAnimInterpolatorSetCurrentAnim(&pHAH_Chocola->currentAnim->pCurrentAnim, &pHAA_List_Chocola[0]->interpInfo);
			RpHAnimHierarchyAttach(pHAH_Chocola);
			RpHAnimHierarchyUpdateMatrices(pHAH_Chocola);
			RtAnimInterpolatorSetCurrentTime(pHAH_Chocola->currentAnim, 0.0f);
			RtAnimInterpolatorAddAnimTime(pHAH_Chocola->currentAnim, 0.0f);
			chocolaPtr->head.pFrame_Root = pHAH_Chocola->parentFrame;
			SearchNodeFrameFromNodeID(1, pHAH_Chocola, (PL_NODE_PARAMETER*)&chocolaPtr->head);
		}
	}

	C_COLLIInit(1u, &chocolaPtr->ccl, &Cheese_Col, 1);
}

FastFunctionHook<void, TObjTeam*, unsigned int, char> loadCreamAndCheese_h(0x5C1580);

void loadCreamAndCheese_r(TObjTeam* Team, unsigned int formationType, char a3)
{
	loadCreamAndCheese_h.Original(Team, formationType, a3);
	LoadChocola();
}


void InitChocola()
{
	auto config = GetConfig();
	if (config.EnableChocola)
	{
		loadCreamAndCheese_h.Hook(loadCreamAndCheese_r);
	}
}
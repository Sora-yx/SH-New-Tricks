#include "pch.h"

//Amy's bird from SA1, runs as a custom task.
// Layout must stay identical to TObject
class TObjBird : public TaskObject
{
public:
	TObjBird();
	~TObjBird() override;

	void Exec() override;
	void Disp() override;

	OBJ_MoveOnGround objMove{};
	signed __int8 playerno = -1;
	signed __int8 animno = 0;
	signed __int16 mode = 0;
	RwV3d pos_Target{};
	RwV3d pos{};
	sAngle ang{};
	float spd = 0.0f;
	float dist_Target = 0.0f;
	float nframe = 0.0f;
	RwV3d pos_shadow{};
	sRealAngle3 ang_shadow{};
};

static_assert(offsetof(TObjBird, objMove) == 0x28, "TObjBird members must start right after TObject");

TObjBird* birdPtr = nullptr;
RpHAnimHierarchy* pHAH_Bird = nullptr;
RtAnimAnimation* pHAA_List_Bird[7] = { nullptr };
RpClump* TObjBirdPclump[2] = { nullptr };
RwTexDictionary* BirdTexDictionary = nullptr;


TObjBird::TObjBird() : TaskObject(TL_03, "TObjBird")
{
	ObjMoveOnGroundFv(&objMove);
}


TObjBird::~TObjBird()
{
	printf("Deleted Birbo\n");

	for (uint16_t i = 0; i < LengthOfArray(pHAA_List_Bird); i++)
	{
		if (pHAA_List_Bird[i])
		{
			RtAnimAnimationDestroy(pHAA_List_Bird[i]);
			pHAA_List_Bird[i] = nullptr;
		}
	}

	for (uint16_t i = 0; i < LengthOfArray(TObjBirdPclump); i++)
	{
		if (TObjBirdPclump[i])
		{
			RpClumpDestroy(TObjBirdPclump[i]);
			TObjBirdPclump[i] = nullptr;
		}
	}

	pHAH_Bird = nullptr;

	if (BirdTexDictionary)
	{
		RwTexDictionaryDestroy(BirdTexDictionary);
		BirdTexDictionary = nullptr;
	}

	if (birdPtr == this)
		birdPtr = nullptr;
}


void TObjBird::Disp()
{
	if (playerno == -1)
		return;

	auto p = playerTop[playerno];
	if (p)
	{
		if (p->mode == 999 || p->charMode == CHAR_MODE_Inactive)
			return;
	}

	if (TObjBirdPclump[0])
		RPClumpRender(TObjBirdPclump[0]);
}


void TObjBird::Exec()
{
	if (pHAH_Bird)
	{
		nframe += 0.5f;
		float timea = nframe * 0.016f;
		RtAnimInterpolatorSetCurrentTime(pHAH_Bird->currentAnim, timea);
		RpHAnimHierarchyUpdateMatrices(pHAH_Bird);
	}

	if (playerno == -1)
	{
		for (uint8_t i = 0; i < PMax; i++)
		{
			auto p = playerTop[i];

			if (p && p->characterKind == Char_Amy)
			{
				playerno = i;
				auto v5 = GetTeamCharacterIdFromCCLCharacterId(playerTop[(char)i]->C_COLLI_.character_id);
				RpClumpForAllAtomics(
					TObjBirdPclump[0],
					(RpAtomicCallBack)plCallbackRpAtomicToSetRenderCallbackToUseLight,
					(void*)i);

				break;
			}
		}

		if (playerno == -1)
			return;
	}

	auto p = playerTop[playerno];

	if (!p)
		return;

	//bird->ang.y = AdjustAngle(bird->ang.y, 0x8000 - p->ang.y, 1024);

	this->ang = p->ang;
	this->ang.y -= 0x4000; //to match heroes rot
	this->ang.x += 16;
	this->ang.z += 1024;

	RwV3d dest;
	dest.x = njCos(this->ang.x) * 3.0f + p->position.x;
	dest.y = njSin(this->ang.z) + 12.0f + p->position.y;
	dest.z = njSin(this->ang.x) * 3.0f + p->position.z;

	dist_Target = sqrtf(powf(dest.x - pos.x, 2) + powf(dest.y - pos.y, 2) + powf(dest.z - pos.z, 2));

	if (dist_Target >= 200.0f)
	{
		pos = dest;
	}
	else
	{
		this->pos.x += (dest.x - this->pos.x) * 0.25f;
		this->pos.y += (dest.y - this->pos.y) * 0.25f;
		this->pos.z += (dest.z - this->pos.z) * 0.25f;
	}

	if (TObjBirdPclump[0])
	{

		float Cos = 1.0f - (sine[-(ang.y) & 0xffff]);
		float Sin = (sine[-(ang.y) - 0x4000u & 0xffff]);
		auto frameMdl = (RwFrame*)TObjBirdPclump[0]->object.parent;
		RwMatrixRotateOneMinusCosineSine(&frameMdl->modelling, &AxisY, Cos, Sin, rwCOMBINEREPLACE);
		RwFrameTranslate(frameMdl, &pos, rwCOMBINEPOSTCONCAT);
	}

}


void LoadAmyBird()
{
	PrintMessage("Init Amy Bird Task..\n");


	for (uint8_t i = 0; i < PMax; i++)
	{
		auto P = playerTop[i];
		if (P)
		{
			if (P->characterKind == Char_Amy)
			{
				PrintMessage("Found Amy, execution of the task will continue\n");
				break;
			}
		}
	}

	auto oneFileMem = (ONEFILE*)RwEngineInstance->memoryFuncs.rwmalloc(sizeof(ONEFILE));
	bool modelLoaded = false;
	if (oneFileMem)
	{
		auto birdOneFile = OneFileCtor((char*)"playmodel/bird.one", oneFileMem, 1);
		if (birdOneFile && birdOneFile->memInfo.length > 0)
		{
			modelLoaded = true;
			PrintMessage("Successfully Loaded One File Bird.\n");
		}

	}

	if (!modelLoaded)
	{
		PrintMessage("Failed to load One File Bird.\n");
		return;
	}

	void* BufferData = RwEngineInstance->memoryFuncs.rwmalloc(0x19000);
	if (!BirdTexDictionary) //skip if already loaded
	{
		//3 is texID
		BirdTexDictionary = OneFileLoadTextureDictionary(3, BufferData, oneFileMem);
	}

	if (BirdTexDictionary)
		RwTexDictionarySetCurrent(BirdTexDictionary);

	birdPtr = new TObjBird();

	//load model
	TObjBirdPclump[0] = OneFileLoadClump(2, BufferData, oneFileMem); //model


	uint8_t indexOneFile = 4;
	pHAA_List_Bird[0] = OneFileLoadHAnimation(indexOneFile, (void*)BufferData, oneFileMem);


	if (BufferData)
		RwEngineInstance->memoryFuncs.rwfree((void*)BufferData);

	ReleaseOneFile(oneFileMem);
	RwEngineInstance->memoryFuncs.rwfree(oneFileMem);

	if (TObjBirdPclump[0] && pHAA_List_Bird[0])
	{
		if (!pHAH_Bird)
		{
			auto v28 = &TObjBirdPclump[0]->object.parent;
			auto anim = RpHAnimFrameGetHierarchy((RwFrame*)TObjBirdPclump[0]->object.parent);
			if (!anim)
			{
				RwFrameForAllChildren((RwFrame*)*v28, GetChildFrameHierarchy, &anim);
			}

			pHAH_Bird = anim;
		}

		if (pHAH_Bird)
		{
			RpClumpForAllAtomics(TObjBirdPclump[0], SetHierarchyForSkinAtomic, pHAH_Bird);
			RtAnimInterpolatorSetCurrentAnim(&pHAH_Bird->currentAnim->pCurrentAnim, &pHAA_List_Bird[0]->interpInfo);
			RpHAnimHierarchyAttach(pHAH_Bird);
			RpHAnimHierarchyUpdateMatrices(pHAH_Bird);
			RtAnimInterpolatorSetCurrentTime(pHAH_Bird->currentAnim, 0.0f);
			RtAnimInterpolatorAddAnimTime(pHAH_Bird->currentAnim, 0.0f);
		}
	}
}


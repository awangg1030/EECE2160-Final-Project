#include "SpiderLeg.cpp"

#define Knee_Up_Base 60
#define Knee_Down_Base 45
#define HipF_Base -20
#define HipM_Base 0
#define HipB_Base 20
#define Ankle_Base 45

class Spider {
	typedef enum{
		LEG_RF,
		LEG_RM,
		LEG_RB,
		LEG_LF,
		LEG_LM,
		LEG_LB,
		LEG_NUM
	} LEG_ID;

	typedef enum{
		TRIPOD1,    //RF LM RB
		TRIPOD2,	//LF RM LB
		TRIPOD_NUM
	} TRIPOD_ID;

	typedef enum{
		FWD,
		BACK
	} DIR;

	SpiderLeg *m_szLeg[LEG_NUM];
  
	TRIPOD_ID lastStep;
	DIR lastDir;
	MMap* _mmio;
	float m_hipPos[LEG_NUM];   // current hip offset from base for each leg

public:

	Spider()
	{
		_mmio = new MMap();		
		int szMotorID[] = {
			/* LEG_RF */ 0, 1, 2,
			/* LEG_RM */ 3, 4, 5,
			/* LEG_RB */ 6, 7, 8,
			/* LEG_LF */ 9, 10, 11,
			/* LEG_LM */ 12, 13, 14,
			/* LEG_LB */ 15, 16, 17};

		for (int i = 0; i < LEG_NUM; i++)
		{
			// Reverse the angles on all of the RHS motors
			m_szLeg[i] = new SpiderLeg(_mmio, szMotorID[i * 3], szMotorID[i * 3 + 1], szMotorID[i * 3 + 2], i == LEG_RF || i == LEG_RB || i == LEG_RM);
		}
		lastStep = TRIPOD2;
		lastDir = FWD;
		for (int i = 0; i < LEG_NUM; i++) m_hipPos[i] = 0;
	}

	~Spider() { for (int i = 0; i < LEG_NUM; i++)  delete m_szLeg[i]; }

	void Init()
	{
		//// Init -- The servo angle needs to be explicitly set to 0.0 to enable.
		for (int i = 0; i < LEG_NUM; i++){
			m_szLeg[i]->MoveJoint(SpiderLeg::Hip, 0.0);
			WaitReady();
			m_szLeg[i]->MoveJoint(SpiderLeg::Knee, 0.0);
			WaitReady();
			m_szLeg[i]->MoveJoint(SpiderLeg::Ankle, 0.0);
			WaitReady();
		}
		WaitReady();
	}

	bool WaitReady()
	{
		bool bReady = false;
		while (!bReady) bReady = IsReady();
		return bReady;
	}

	bool IsReady()
	{
		bool bReady = true;
		for (int i = 0; i < LEG_NUM && bReady; i++)
			if (!m_szLeg[i]->IsReady()) bReady = false;
		return bReady;
	}

private:
	static bool InTripod1(int leg)
	{
		return leg == LEG_RF || leg == LEG_LM || leg == LEG_RB;
	}

	// dirR / dirL: +1 = that side's legs drive the body forward, -1 = backward
	void Step(float dirR, float dirL)
	{
		const float STROKE = 20.0;
		const float hipBase[LEG_NUM] = {HipF_Base, HipM_Base, HipB_Base,
		                                HipF_Base, HipM_Base, HipB_Base};
		float dir[LEG_NUM];
		for (int i = 0; i < LEG_NUM; i++)
			dir[i] = (i < LEG_LF) ? dirR : dirL;   // RF,RM,RB come first

		// Swing the tripod whose legs are furthest from the start of the desired stroke
		float score[2] = {0, 0};
		for (int i = 0; i < LEG_NUM; i++)
			score[InTripod1(i) ? 0 : 1] += dir[i] * (-m_hipPos[i]);

		TRIPOD_ID swing;
		if (score[0] > score[1])      swing = TRIPOD1;
		else if (score[1] > score[0]) swing = TRIPOD2;
		else swing = (lastStep == TRIPOD1) ? TRIPOD2 : TRIPOD1;   // tie: just alternate

		bool swingIsT1 = (swing == TRIPOD1);

		// 1. Lift swing legs
		for (int i = 0; i < LEG_NUM; i++)
			if (InTripod1(i) == swingIsT1)
				m_szLeg[i]->MoveJoint(SpiderLeg::Knee, Knee_Up_Base);
		WaitReady();

		// 2. Swing legs reach forward (in their stroke direction), stance legs sweep back
		for (int i = 0; i < LEG_NUM; i++)
		{
			bool isSwing = (InTripod1(i) == swingIsT1);
			m_hipPos[i] = (isSwing ? dir[i] : -dir[i]) * STROKE;
			m_szLeg[i]->MoveJoint(SpiderLeg::Hip, hipBase[i] + m_hipPos[i]);
		}
		WaitReady();

		// 3. Lower swing legs
		for (int i = 0; i < LEG_NUM; i++)
			if (InTripod1(i) == swingIsT1)
				m_szLeg[i]->MoveJoint(SpiderLeg::Knee, Knee_Down_Base);
		WaitReady();

		lastStep = swing;
	}

public:
	void MoveForward()   { Step( 1,  1); lastDir = FWD;  }
	void MoveBackward()  { Step(-1, -1); lastDir = BACK; }
	void TurnLeft()      { Step( 1, -1); }
	void TurnRight()     { Step(-1,  1); }

	void MoveTripod(TRIPOD_ID Tripod, SpiderLeg::JOINT_ID Joint, float AngleF, float AngleM, float AngleB)
	{
		if (Tripod == 0){
			m_szLeg[LEG_RF]->MoveJoint(Joint, AngleF);
			m_szLeg[LEG_LM]->MoveJoint(Joint, AngleM);
			m_szLeg[LEG_RB]->MoveJoint(Joint, AngleB);
		}
		else{
			m_szLeg[LEG_LF]->MoveJoint(Joint, AngleF);
			m_szLeg[LEG_RM]->MoveJoint(Joint, AngleM);
			m_szLeg[LEG_LB]->MoveJoint(Joint, AngleB);
		}
	}

	void Standup()
	{
		bool bSuccess;

		//// Stand up  -- Adjust Hip

		float fszJoin0Angle[] = {HipF_Base, 0, HipB_Base,
								HipF_Base, 0, HipB_Base};
		for (int i = 0; i < LEG_NUM; i++)
			m_szLeg[i]->MoveJoint(SpiderLeg::Hip, fszJoin0Angle[i]);
		
		bSuccess = WaitReady();

		//// Stand up  -- Adjust Knee ankle
		float KneeAngle = 90;
		const float AnkleAngle = 45.0;
		while (bSuccess && KneeAngle >= 45.0)
		{
			for (int i = 0; i < LEG_NUM; i++)
			{
				m_szLeg[i]->MoveJoint(SpiderLeg::Knee, KneeAngle);
				m_szLeg[i]->MoveJoint(SpiderLeg::Ankle, AnkleAngle);
			} 
			bSuccess = WaitReady();
			KneeAngle -= 5.0;
		}
		
		if (bSuccess) Reset();
	}

	void Reset()
	{
		float fszJoin0Angle[] = {HipF_Base, 0, HipB_Base,
								 HipF_Base, 0, HipB_Base};

		////////////////////////
		////Reset Hip Knee ankle
		for (int i = 0; i < LEG_NUM - 3; i++)
		{
			m_szLeg[i]->MoveJoint(SpiderLeg::Knee, Knee_Up_Base);
			m_szLeg[LEG_NUM - i - 1]->MoveJoint(SpiderLeg::Knee, Knee_Up_Base);
			m_szLeg[i]->MoveJoint(SpiderLeg::Hip, fszJoin0Angle[i]);
			m_szLeg[LEG_NUM - i - 1]->MoveJoint(SpiderLeg::Hip, fszJoin0Angle[LEG_NUM - i - 1]);
			m_szLeg[i]->MoveJoint(SpiderLeg::Ankle, Ankle_Base);
			m_szLeg[LEG_NUM - i - 1]->MoveJoint(SpiderLeg::Ankle, Ankle_Base);
			WaitReady();
			m_szLeg[i]->MoveJoint(SpiderLeg::Knee, Knee_Down_Base);
			m_szLeg[LEG_NUM - i - 1]->MoveJoint(SpiderLeg::Knee, Knee_Down_Base);
			WaitReady();
		}

		// Tracked hip offsets now match the physical base pose
		for (int i = 0; i < LEG_NUM; i++) m_hipPos[i] = 0;
	}

};
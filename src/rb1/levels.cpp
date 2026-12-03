// Levels/Level_1.as to Level_17.as of Red Ball (Tournament Edition), ported to C++.
// Converted with a script from the decompiled ActionScript (shape lists kept as the original
// literals, parsed by Level::CreateBody), then fixed by hand where the AS3 had no direct C++ form.
#include "level.h"
#include "../engine/audio.h"
#include <cmath>
#include <string>
#include <vector>

namespace rb1 {

using std::fmod;

// ---- Level_1
class Level_1 : public Level {
public:
	Level_1(Library *lib) : Level(lib, "Levels.Level_1", 1) {

		id = 1;
		CreateBody("startPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[200,0],[200,20],[0,20],[0,0]]]");
		CreateBody("exitPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[300,0],[300,20],[0,20],[0,0]]]");
		CreateBody("barier","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[20,0],[20,50],[0,50]]]");
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 550)
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
	}
};


// ---- Level_2
class Level_2 : public Level {
public:
	b2Body *movePlatformBody = nullptr;
	int movePlatformBodyDirection = 0;
	Level_2(Library *lib) : Level(lib, "Levels.Level_2", 2) {

		id = 2;
		CreateBody("firstPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[166,0],[166,20],[0,20],[0,0]]]");
		CreateBody("platformTriangle","Polygon",0,defaultFriction,defaultRestitution,"[[[166,0],[166,20],[0,20],[0,0]]]");
		CreateBody("triangleBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[68,67],[0,67],[68,15]]]");
		CreateBody("ballPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[166,0],[166,20],[0,20],[0,0]]]");
		b2Body *_loc1_ = CreateBody("kickBall","Circle",3 * defaultDensity,defaultFriction,defaultRestitution,"[54]");
		CreateBody("jump1","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		movePlatformBody = CreateBody("movePlatform","Polygon",defaultDensity,3 * defaultFriction,defaultRestitution,"[[[40,-5],[40,5],[-40,5],[-40,-5]]]");
		CreateBody("exitPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[166,0],[166,20],[0,20],[0,0]]]");
		b2DistanceJointDef _loc2_;
		b2PrismaticJointDef _loc3_;
		b2MouseJointDef _loc4_;
		_loc2_.Initialize(_loc1_,m_ground,b2Vec2(148 / m_physScale,305 / m_physScale),b2Vec2(87 / m_physScale,209 / m_physScale));
		m_world->CreateJoint(&_loc2_);
		_loc3_.Initialize(movePlatformBody,m_ground,movePlatformBody->GetWorldCenter(),b2Vec2(1,0));
		_loc3_.enableLimit = false;
		_loc3_.enableMotor = false;
		movePlatformBodyDirection = 1;
		m_world->CreateJoint(&_loc3_);
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 550)
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(C("movePlatform")->x() < 390)
		{
			movePlatformBodyDirection = 1;
		}
		if(C("movePlatform")->x() > 550)
		{
			movePlatformBodyDirection = -1;
		}
		movePlatformBody->SetLinearVelocity(b2Vec2(2 * movePlatformBodyDirection,0));
	}
};


// ---- Level_3
class Level_3 : public Level {
public:
	b2Body *movePlatform1Body = nullptr;
	b2Body *movePlatform2Body = nullptr;
	int movePlatform1BodyDirection = 0;
	int movePlatform2BodyDirection = 0;
	Level_3(Library *lib) : Level(lib, "Levels.Level_3", 3) {

		id = 3;
		CreateBody("firstPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[150,0],[150,20],[0,20],[0,0]]]");
		CreateBody("shipPlatform1","Polygon",0,defaultFriction,defaultRestitution,"[[[250,0],[250,20],[0,20],[0,0]]]");
		CreateBody("shipPlatform2","Polygon",0,defaultFriction,defaultRestitution,"[[[250,0],[250,20],[0,20],[0,0]]]");
		movePlatform1Body = CreateBody("movePlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[150,0],[150,10],[0,10],[0,0]]]");
		movePlatform2Body = CreateBody("movePlatform2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[150,0],[150,10],[0,10],[0,0]]]");
		CreateBody("exitPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[450,0],[450,20],[0,20],[0,0]]]");
		b2PrismaticJointDef _loc1_;
		_loc1_.Initialize(movePlatform1Body,m_ground,movePlatform1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.enableLimit = false;
		_loc1_.enableMotor = false;
		m_world->CreateJoint(&_loc1_);
		movePlatform1BodyDirection = 1;
		_loc1_.Initialize(movePlatform2Body,m_ground,movePlatform2Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.enableLimit = false;
		_loc1_.enableMotor = false;
		m_world->CreateJoint(&_loc1_);
		movePlatform2BodyDirection = 1;
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 650)
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(C("movePlatform1")->y() < 270)
		{
			movePlatform1BodyDirection = 1;
		}
		if(C("movePlatform1")->y() > 425)
		{
			movePlatform1BodyDirection = -1;
		}
		movePlatform1Body->SetLinearVelocity(b2Vec2(0,3 * movePlatform1BodyDirection));
		if(C("movePlatform2")->y() < 116)
		{
			movePlatform2BodyDirection = 1;
		}
		if(C("movePlatform2")->y() > 271)
		{
			movePlatform2BodyDirection = -1;
		}
		movePlatform2Body->SetLinearVelocity(b2Vec2(0,3 * movePlatform2BodyDirection));
	}
};


// ---- Level_4
class Level_4 : public Level {
public:
	bool killBoom1Up = false;
	bool killBoom3Up = false;
	b2Body *axe2Body = nullptr;
	b2Body *killBoom1Body = nullptr;
	b2Body *killBoom2Body = nullptr;
	b2Body *axe1Body = nullptr;
	b2Body *killBoom3Body = nullptr;
	b2Body *dropPlatformBody = nullptr;
	bool killBoom2Up = false;
	Level_4(Library *lib) : Level(lib, "Levels.Level_4", 4) {

		b2RevoluteJointDef _loc2_;
		id = 4;
		CreateBody("mainPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[810,0],[810,20],[0,20],[0,0]]]");
		CreateBody("firstFloor","Polygon",0,defaultFriction,defaultRestitution,"[[[200,0],[200,20],[0,20],[0,0]]]");
		CreateBody("secondFloor1","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		CreateBody("secondFloor2","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		CreateBody("secondFloor3","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		CreateBody("step","Polygon",0,defaultFriction,defaultRestitution,"[[[117,-10],[202,-10],[117,12]],[[92,12],[117,12],[92,34]],[[117,12],[202,-10],[150,16],[92,34]],[[70,34],[92,34],[150,122],[70,57]],[[45,57],[70,57],[45,76]],[[24,76],[45,76],[24,99]],[[45,76],[70,57],[24,99]],[[0,99],[24,99],[0,122]],[[24,99],[70,57],[150,122],[0,122]],[[150,122],[92,34],[150,16]],[[202,16],[150,16],[202,-10]]]");
		dropPlatformBody = CreateBody("dropPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[130,0],[130,10],[0,10],[0,0]]]");
		CreateBody("axePlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[850,0],[850,20],[0,20],[0,0]]]");
		killBoom1Body = CreateBody("killBoom1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[19.5,-267.5],[19.5,-31.5],[-19.5,-31.5],[-19.5,-267.5]],[[-19.5,-31.5],[19.5,-31.5],[50.5,0.5],[-47.5,0.5]]]");
		killBoom2Body = CreateBody("killBoom2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[19.5,-267.5],[19.5,-31.5],[-19.5,-31.5],[-19.5,-267.5]],[[-19.5,-31.5],[19.5,-31.5],[50.5,0.5],[-47.5,0.5]]]");
		killBoom3Body = CreateBody("killBoom3","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[19.5,-267.5],[19.5,-31.5],[-19.5,-31.5],[-19.5,-267.5]],[[-19.5,-31.5],[19.5,-31.5],[50.5,0.5],[-47.5,0.5]]]");
		axe1Body = CreateBody("axe1","Polygon",2 * defaultDensity,defaultFriction,defaultRestitution,"[[[25.5,-1.5],[40.5,-1.5],[40.5,113.5],[25.5,113.5]],[[0.5,116.5],[25.5,113.5],[40.5,113.5],[67.5,116.5],[67.5,175.5],[0.5,175.5]]]");
		axe2Body = CreateBody("axe2","Polygon",2 * defaultDensity,defaultFriction,defaultRestitution,"[[[25.5,-1.5],[40.5,-1.5],[40.5,113.5],[25.5,113.5]],[[0.5,116.5],[25.5,113.5],[40.5,113.5],[67.5,116.5],[67.5,175.5],[0.5,175.5]]]");
		b2PrismaticJointDef _loc1_;
		_loc2_ = b2RevoluteJointDef();
		_loc1_.Initialize(killBoom1Body,m_ground,killBoom1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.enableLimit = false;
		_loc1_.enableMotor = false;
		m_world->CreateJoint(&_loc1_);
		killBoom1Up = true;
		_loc1_.Initialize(killBoom2Body,m_ground,killBoom2Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.enableLimit = false;
		_loc1_.enableMotor = false;
		m_world->CreateJoint(&_loc1_);
		killBoom1Up = true;
		_loc1_.Initialize(killBoom3Body,m_ground,killBoom3Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.enableLimit = false;
		_loc1_.enableMotor = false;
		m_world->CreateJoint(&_loc1_);
		killBoom1Up = true;
		_loc2_.Initialize(axe1Body,m_ground,b2Vec2(785 / m_physScale,127 / m_physScale));
		m_world->CreateJoint(&_loc2_);
		_loc2_.Initialize(axe2Body,m_ground,b2Vec2(1077 / m_physScale,127 / m_physScale));
		m_world->CreateJoint(&_loc2_);
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 650 || myContactListener->has(killBoom1Body) || myContactListener->has(killBoom2Body) || myContactListener->has(killBoom3Body) || myContactListener->has(axe1Body) || myContactListener->has(axe2Body))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(myContactListener->has(dropPlatformBody))
		{
			m_world->DestroyBody(dropPlatformBody);
			dropPlatformBody = CreateBody("dropPlatform","Polygon",3 * defaultDensity,defaultFriction,defaultRestitution,"[[[130,0],[130,10],[0,10],[0,0]]]");
		}
		if(C("killBoom1")->y() > 436)
		{
			killBoom1Up = true;
		}
		if(C("killBoom1")->y() < 327)
		{
			killBoom1Up = false;
		}
		if(killBoom1Up)
		{
			killBoom1Body->SetLinearVelocity(b2Vec2(0,-2));
		}
		if(C("killBoom2")->y() > 436)
		{
			killBoom2Up = true;
		}
		if(C("killBoom2")->y() < 327)
		{
			killBoom2Up = false;
		}
		if(killBoom2Up)
		{
			killBoom2Body->SetLinearVelocity(b2Vec2(0,-2));
		}
		if(C("killBoom3")->y() > 436)
		{
			killBoom3Up = true;
		}
		if(C("killBoom3")->y() < 327)
		{
			killBoom3Up = false;
		}
		if(killBoom3Up)
		{
			killBoom3Body->SetLinearVelocity(b2Vec2(0,-2));
		}
	}
};


// ---- Level_5
class Level_5 : public Level {
public:
	b2Body *greenPlatformBody = nullptr;
	b2Body *blueBarierBody = nullptr;
	Level_5(Library *lib) : Level(lib, "Levels.Level_5", 5) {

		id = 5;
		CreateBody("firstPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[298.45,0],[298.45,0.3],[0,20],[0,0]],[[298.45,0.3],[300,0.3],[300,20],[0,20]]]");
		blueBarierBody = CreateBody("blueBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[10,0],[10,100],[0,100]]]");
		CreateBody("mainPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[594.9,0],[594.9,136],[0,136],[0,116],[195.95,0]]]");
		CreateBody("rightBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[30,0],[1.05,251],[0,251]],[[1.05,251],[30,0],[30,251.95],[1.05,251.95]]]");
		CreateBody("jumpPlatform","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[226.95,0],[226.95,7],[0,7],[0,0]]]");
		greenPlatformBody = CreateBody("greenPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[85,0],[85,15],[0,15],[0,0]]]");
		CreateBody("littleBall","Circle",defaultDensity,defaultFriction,defaultRestitution,"[13]");
		CreateBody("bigBall","Circle",2 * defaultDensity,defaultFriction,defaultRestitution,"[83.5]");
		C("blueCheck")->stop();
		C("greenCheck")->stop();
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 650)
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(playerBox->hitTestObject(C("blueCheck")) && C("blueCheck")->current_frame() == 1)
		{
			C("blueCheck")->goto_and_stop(2);
			DestroyBody(blueBarierBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			}
		}
		if(playerBox->hitTestObject(C("greenCheck")) && C("greenCheck")->current_frame() == 1)
		{
			C("greenCheck")->goto_and_stop(2);
			DestroyBody(greenPlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
	}
};


// ---- Level_6
class Level_6 : public Level {
public:
	b2Body *drop2Body = nullptr;
	b2Body *drop3Body = nullptr;
	b2Body *blueBarierBody = nullptr;
	b2Body *greenPlatformBody = nullptr;
	b2Body *drop1Body = nullptr;
	Level_6(Library *lib) : Level(lib, "Levels.Level_6", 6) {

		b2Body *_loc3_ = nullptr;
		b2Body *_loc4_ = nullptr;
		id = 6;
		CreateBody("rampa","Polygon",0,defaultFriction,defaultRestitution,"[[[66.9,0],[66.9,22.15],[0,0]],[[66.9,22.15],[69.8,47.2],[0,0]],[[69.8,47.2],[72.9,68.15],[0,0]],[[72.9,68.15],[77.9,90.15],[0,0]],[[77.9,90.15],[83.9,108.15],[0,0]],[[83.9,108.15],[92.9,127.15],[0,0]],[[92.9,127.15],[103.9,146.15],[0,0]],[[103.9,146.15],[114.9,162.15],[0,261.1],[0,0]],[[114.9,162.15],[127.9,174.15],[0,261.1]],[[127.9,174.15],[146.35,187.35],[0,261.1]],[[146.35,187.35],[165.9,194.65],[0,261.1]],[[165.9,194.65],[183.4,197.65],[279.9,261.1],[0,261.1]],[[279.9,138.15],[279.9,261.1],[271.9,155.65]],[[271.9,155.65],[279.9,261.1],[261.9,171.65]],[[261.9,171.65],[279.9,261.1],[250.4,183.65]],[[250.4,183.65],[279.9,261.1],[234.9,194.15]],[[234.9,194.15],[279.9,261.1],[218.9,198.15]],[[218.9,198.15],[279.9,261.1],[200.4,198.65]],[[200.4,198.65],[279.9,261.1],[183.4,197.65]]]");
		CreateBody("afterJump","Polygon",0,defaultFriction,defaultRestitution,"[[[182,0],[182,20],[0,20],[0,0]]]");
		drop1Body = CreateBody("drop1","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		drop2Body = CreateBody("drop2","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		drop3Body = CreateBody("drop3","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		b2Body *_loc1_ = CreateBody("spin","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[60.55,-65.5],[67.75,-58.6],[26.3,-30.2]],[[5,-89.5],[5,-39.75],[-5,-39.75],[-5,-89.5]],[[5,-39.75],[26.3,-30.2],[-24.35,-31.4],[-24.6,-31.65],[-5,-39.75]],[[-24.6,-31.65],[-24.35,-31.4],[-31.7,-24.5],[-67.9,-57.8],[-61.1,-65.2]],[[-24.35,-31.4],[26.3,-30.2],[-31.45,24.8],[-39.8,4.3],[-39.65,-5.7],[-31.7,-24.5]],[[-88.95,-6.1],[-39.65,-5.7],[-39.8,4.3],[-89.05,3.9]],[[26.3,-30.2],[67.75,-58.6],[32.8,-23],[-24.65,31.55],[-66.7,60.1],[-31.45,24.8]],[[-31.7,24.55],[-31.45,24.8],[-66.7,60.1]],[[-59.6,67.1],[-66.7,60.1],[-24.65,31.55]],[[-4.2,39.8],[-24.65,31.55],[-4.2,39.4]],[[-4.85,89.4],[-4.2,39.8],[5.15,89.5]],[[-4.2,39.8],[-4.2,39.4],[5.8,39.6],[5.15,89.5]],[[-4.2,39.4],[-24.65,31.55],[32.4,23],[32.65,23.2],[26.15,30.3],[5.8,39.6]],[[25.9,30.6],[26.15,30.3],[32.65,23.2],[70.2,55.6],[63.7,63.2]],[[32.65,23.2],[32.4,23],[39.75,4.45]],[[32.4,23],[-24.65,31.55],[32.8,-23],[39.65,-5.55],[39.75,4.45]],[[89.05,4],[39.75,4.45],[39.65,-5.55],[88.95,-6]],[[33,-22.8],[32.8,-23],[67.75,-58.6]]]");
		CreateBody("voronkaLeft","Polygon",0,0,defaultRestitution,"[[[0,284.45],[105.5,224],[107.5,227],[1.5,288]],[[105.5,224],[112.5,216.5],[115.5,219],[107.5,227]],[[112.5,216.5],[115.5,208],[115.5,219]],[[115.5,208],[115.5,68.5],[115.5,219]],[[115.5,219],[115.5,68.5],[119.5,67.5],[119.5,208]],[[115.5,68.5],[88.5,34.5],[92.5,32],[119.5,67.5]],[[88.5,34.5],[83.5,0],[88,0],[92.5,32]]]");
		CreateBody("voronkaRight","Polygon",0,0,defaultRestitution,"[[[0,306.2],[105.5,245.75],[107.5,248.75],[1.5,309.75]],[[105.5,245.75],[113.65,240.2],[107.5,248.75]],[[113.65,240.2],[120.4,233.95],[115.4,243.2],[107.5,248.75]],[[120.4,233.95],[124.9,226.45],[123.4,235.7],[115.4,243.2]],[[124.9,226.45],[128.65,216.95],[127.9,227.45],[123.4,235.7]],[[128.65,216.95],[130.25,207.95],[131.9,218.2],[127.9,227.45]],[[130.25,207.95],[130.25,67.5],[134.25,68.5],[134.25,207.95],[133.4,212.95],[131.9,218.2]],[[130.25,67.5],[157.25,32],[161.25,34.5],[134.25,68.5]],[[157.25,32],[161.75,0],[166.25,0],[161.25,34.5]]]");
		CreateBody("rampa2","Polygon",0,defaultFriction,defaultRestitution,"[[[129.9,0],[129.9,26.4],[58.9,26.4],[0,0]],[[279.9,191.15],[279.9,284.1],[271.9,208.65]],[[271.9,208.65],[279.9,284.1],[261.9,224.65]],[[261.9,224.65],[279.9,284.1],[250.4,236.65]],[[250.4,236.65],[279.9,284.1],[234.9,247.15]],[[234.9,247.15],[279.9,284.1],[218.9,251.15]],[[279.9,284.1],[0,284.1],[200.4,251.65],[218.9,251.15]],[[200.4,251.65],[0,284.1],[183.4,250.65]],[[183.4,250.65],[0,284.1],[165.9,247.65]],[[165.9,247.65],[0,284.1],[146.35,240.35]],[[146.35,240.35],[0,284.1],[127.9,227.15]],[[127.9,227.15],[0,284.1],[114.9,215.15]],[[114.9,215.15],[0,284.1],[103.9,199.15]],[[103.9,199.15],[0,284.1],[92.9,180.15]],[[0,284.1],[0,0],[83.9,161.15],[92.9,180.15]],[[83.9,161.15],[0,0],[77.9,143.15]],[[77.9,143.15],[0,0],[72.9,121.15]],[[72.9,121.15],[0,0],[58.9,26.4]]]");
		CreateBody("beforeBackBalls","Polygon",0,defaultFriction,defaultRestitution,"[[[182,0],[182,20],[0,20],[0,0]]]");
		b2Body *_loc2_ = CreateBody("backBall1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[14.75,-16.85],[18.5,-12.7],[22.25,-3.1],[22.35,2.5],[18.3,13],[14.65,16.95],[3.25,22.15],[-2.4,22.25],[-13.85,17.7],[-17.65,13.9],[-22.35,2.4],[-22.25,-3.15],[-17.8,-13.65],[-13.8,-17.65],[-2.85,-22.15],[2.8,-22.15]],[[2.8,-50],[2.8,-22.15],[-2.85,-22.15],[-2.85,-50]],[[-49.95,-3.4],[-22.25,-3.15],[-22.35,2.4],[-50,2.2]],[[-2.75,49.95],[-2.4,22.25],[3.25,22.15],[2.85,50]],[[50,2.25],[22.35,2.5],[22.25,-3.1],[49.9,-3.35]]]");
		_loc3_ = CreateBody("backBall2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[14.75,-16.85],[18.5,-12.7],[22.25,-3.1],[22.35,2.5],[18.3,13],[14.65,16.95],[3.25,22.15],[-2.4,22.25],[-13.85,17.7],[-17.65,13.9],[-22.35,2.4],[-22.25,-3.15],[-17.8,-13.65],[-13.8,-17.65],[-2.85,-22.15],[2.8,-22.15]],[[2.8,-50],[2.8,-22.15],[-2.85,-22.15],[-2.85,-50]],[[-49.95,-3.4],[-22.25,-3.15],[-22.35,2.4],[-50,2.2]],[[-2.75,49.95],[-2.4,22.25],[3.25,22.15],[2.85,50]],[[50,2.25],[22.35,2.5],[22.25,-3.1],[49.9,-3.35]]]");
		_loc4_ = CreateBody("backBall3","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[14.75,-16.85],[18.5,-12.7],[22.25,-3.1],[22.35,2.5],[18.3,13],[14.65,16.95],[3.25,22.15],[-2.4,22.25],[-13.85,17.7],[-17.65,13.9],[-22.35,2.4],[-22.25,-3.15],[-17.8,-13.65],[-13.8,-17.65],[-2.85,-22.15],[2.8,-22.15]],[[2.8,-50],[2.8,-22.15],[-2.85,-22.15],[-2.85,-50]],[[-49.95,-3.4],[-22.25,-3.15],[-22.35,2.4],[-50,2.2]],[[-2.75,49.95],[-2.4,22.25],[3.25,22.15],[2.85,50]],[[50,2.25],[22.35,2.5],[22.25,-3.1],[49.9,-3.35]]]");
		CreateBody("finishPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		b2RevoluteJointDef _loc5_;
		_loc5_.Initialize(_loc1_,m_ground,b2Vec2(722 / m_physScale,323 / m_physScale));
		_loc5_.motorSpeed = 0.3 * -b2_pi;
		_loc5_.maxMotorTorque = 5000;
		_loc5_.enableMotor = true;
		m_world->CreateJoint(&_loc5_);
		_loc5_.Initialize(_loc2_,m_ground,_loc2_->GetPosition());
		_loc5_.motorSpeed = 0.2 * b2_pi;
		_loc5_.maxMotorTorque = 5000;
		_loc5_.enableMotor = true;
		m_world->CreateJoint(&_loc5_);
		_loc5_.Initialize(_loc3_,m_ground,_loc3_->GetPosition());
		_loc5_.motorSpeed = 0.2 * b2_pi;
		_loc5_.maxMotorTorque = 5000;
		_loc5_.enableMotor = true;
		m_world->CreateJoint(&_loc5_);
		_loc5_.Initialize(_loc4_,m_ground,_loc4_->GetPosition());
		_loc5_.motorSpeed = 0.2 * b2_pi;
		_loc5_.maxMotorTorque = 5000;
		_loc5_.enableMotor = true;
		m_world->CreateJoint(&_loc5_);
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 1060)
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(myContactListener->has(drop1Body))
		{
			m_world->DestroyBody(drop1Body);
			drop1Body = CreateBody("drop1","Polygon",3 * defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		}
		if(myContactListener->has(drop2Body))
		{
			m_world->DestroyBody(drop2Body);
			drop2Body = CreateBody("drop2","Polygon",3 * defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		}
		if(myContactListener->has(drop3Body))
		{
			m_world->DestroyBody(drop3Body);
			drop3Body = CreateBody("drop3","Polygon",3 * defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		}
	}
};


// ---- Level_7
class Level_7 : public Level {
public:
	static bool redCheckLevel;
	b2Body *starBody = nullptr;
	b2Body *movePlatform2Body = nullptr;
	b2Body *bluePlatformBody = nullptr;
	int movePlatform2BodyDirection = 0;
	b2Body *jumpPlatform1Body = nullptr;
	b2Body *redWallBody = nullptr;
	b2PrismaticJoint *jumpPlatform2Joint = nullptr;
	b2Body *movePlatform1Body = nullptr;
	int movePlatform1BodyDirection = 0;
	b2Body *jumpPlatform2Body = nullptr;
	b2PrismaticJoint *jumpPlatform1Joint = nullptr;
	Level_7(Library *lib) : Level(lib, "Levels.Level_7", 7) {

		id = 7;
		CreateBody("firstPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[150,0],[150,20],[0,20],[0,0]]]");
		jumpPlatform1Body = CreateBody("jumpPlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		CreateBody("bigPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[228.2,-82.45],[228.2,-59.45],[-264.8,-47.45],[-264.8,-82.45]],[[-264.8,-47.45],[228.2,-59.45],[-339.8,11.55]],[[-441.75,11.55],[-339.8,11.55],[-527.75,61.5]],[[-339.8,11.55],[228.2,-59.45],[254.2,-59.45],[254.2,-36.45],[-527.75,82.5],[-527.75,61.5]],[[527.75,29],[527.75,82.5],[512.1,42.5]],[[512.1,42.5],[527.75,82.5],[492.9,51.2]],[[492.9,51.2],[527.75,82.5],[475.55,53.2]],[[527.75,82.5],[-527.75,82.5],[457.5,51.7],[475.55,53.2]],[[457.5,51.7],[-527.75,82.5],[415.55,41.25]],[[415.55,41.25],[-527.75,82.5],[309.2,8.55]],[[309.2,8.55],[-527.75,82.5],[280.2,-14.45],[309.2,-14.45]],[[280.2,-14.45],[-527.75,82.5],[254.2,-36.45],[280.2,-36.45]]]");
		b2Body *_loc1_ = CreateBody("potolok","Polygon",0,defaultFriction,defaultRestitution,"[[[257,-78],[257,-19],[-200,44],[-257,-10],[-257,-78]],[[-200,44],[257,-19],[205,33],[-200,78]],[[205,78],[-200,78],[205,33]]]");
		CreateBody("triangle","Polygon",0,defaultFriction,defaultRestitution,"[[[-375.95,-58],[-155.95,-36.75],[257.1,31.15],[-373.9,55]],[[404,55],[-373.9,55],[257.1,31.15],[404,31.2]],[[257.1,31.15],[-155.95,-36.75],[112.1,-53.75]],[[112.1,-53.75],[-155.95,-36.75],[-0.4,-126.95]]]");
		movePlatform1Body = CreateBody("movePlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[75,-5],[75,5],[-75,5],[-75,-5]]]");
		movePlatform2Body = CreateBody("movePlatform2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[75,-5],[75,5],[-75,5],[-75,-5]]]");
		jumpPlatform2Body = CreateBody("jumpPlatform2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		CreateBody("vanna","Polygon",0,defaultFriction,defaultRestitution,"[[[415.5,-92.5],[415.5,-59.05],[194.55,92.45],[164.55,50.45],[234.55,-92.5]],[[-156.45,-89.5],[-63.45,50.45],[-74.45,92.45],[-415.45,-59.55],[-415.45,-89.5]],[[-63.45,50.45],[164.55,50.45],[194.55,92.45],[-74.45,92.45]]]");
		redWallBody = CreateBody("redWall","Polygon",0,defaultFriction,defaultRestitution,"[[[1.5,-61.5],[1.5,61.5],[-18.5,61.5],[-18.5,-61.5]]]");
		if(redCheckLevel)
		{
			DestroyBody(redWallBody);
		}
		b2Body *_loc2_ = CreateBody("bigMovePlatform","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-75,-5],[75,-5],[75,5],[-75,5]]]");
		CreateBody("endPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[150,0],[150,20],[0,20],[0,0]]]");
		int _loc3_ = 1;
		while(_loc3_ <= 18)
		{
			CreateBody(std::string("box") + std::to_string(_loc3_),"Polygon",0.3,defaultFriction,defaultRestitution,"[[[10,-10],[10,10],[-10,10],[-10,-10]]]");
			_loc3_++;
		}
		bluePlatformBody = CreateBody("bluePlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[140,0],[140,20],[0,20],[0,0]]]");
		starBody = CreateBody("star","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-0.25,15],[2,27.85],[-2.15,27.95]],[[2,27.85],[15,29.75],[2.1,32],[-2.05,32.1],[-15,30.2],[-2.15,27.95]],[[0.2,45],[-2.05,32.1],[2.1,32]]]");
		starBody->SetAngularVelocity(-4);
		b2DistanceJointDef _loc4_;
		b2PrismaticJointDef _loc5_;
		_loc4_.Initialize(_loc2_,m_ground,b2Vec2(3077 / m_physScale,-190 / m_physScale),b2Vec2(3005 / m_physScale,-305 / m_physScale));
		m_world->CreateJoint(&_loc4_);
		_loc4_.Initialize(_loc2_,m_ground,b2Vec2(2944 / m_physScale,-190 / m_physScale),b2Vec2(2873 / m_physScale,-305 / m_physScale));
		m_world->CreateJoint(&_loc4_);
		_loc4_.Initialize(starBody,_loc1_,b2Vec2(619 / m_physScale,-51.5 / m_physScale),b2Vec2(552 / m_physScale,-111 / m_physScale));
		m_world->CreateJoint(&_loc4_);
		_loc5_.Initialize(jumpPlatform1Body,m_ground,jumpPlatform1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc5_.lowerTranslation = 0;
		_loc5_.upperTranslation = 1;
		_loc5_.enableLimit = true;
		_loc5_.maxMotorForce = 0;
		_loc5_.motorSpeed = 200;
		_loc5_.enableMotor = true;
		jumpPlatform1Joint = (b2PrismaticJoint *)m_world->CreateJoint(&_loc5_);
		_loc5_.Initialize(jumpPlatform2Body,m_ground,jumpPlatform2Body->GetWorldCenter(),b2Vec2(0,1));
		_loc5_.lowerTranslation = 0;
		_loc5_.upperTranslation = 1;
		_loc5_.enableLimit = true;
		_loc5_.maxMotorForce = 0;
		_loc5_.motorSpeed = 200;
		_loc5_.enableMotor = true;
		jumpPlatform2Joint = (b2PrismaticJoint *)m_world->CreateJoint(&_loc5_);
		_loc5_.Initialize(movePlatform1Body,m_ground,movePlatform1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc5_.enableLimit = false;
		_loc5_.enableMotor = false;
		m_world->CreateJoint(&_loc5_);
		movePlatform1BodyDirection = 1;
		_loc5_.Initialize(movePlatform2Body,m_ground,movePlatform2Body->GetWorldCenter(),b2Vec2(1,0));
		_loc5_.enableLimit = false;
		_loc5_.enableMotor = false;
		m_world->CreateJoint(&_loc5_);
		movePlatform2BodyDirection = 1;
		C("redCheck")->stop();
		C("blueCheck")->stop();
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 500 || myContactListener->has(starBody))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(myContactListener->has(jumpPlatform1Body))
		{
			jumpPlatform1Joint->SetMaxMotorForce(150);
			if(soundIs && !jumpPlatformSoundChannel)
			{
			   jumpPlatformSoundChannel.play(snd.jumpPlatform);
			}
		}
		else
		{
			jumpPlatform1Joint->SetMaxMotorForce(0);
		}
		if(myContactListener->has(jumpPlatform2Body))
		{
			jumpPlatform2Joint->SetMaxMotorForce(170);
			if(soundIs && !jumpPlatformSoundChannel)
			{
			   jumpPlatformSoundChannel.play(snd.jumpPlatform);
			}
		}
		else
		{
			jumpPlatform2Joint->SetMaxMotorForce(0);
		}
		if(C("movePlatform1")->y() < -30)
		{
			movePlatform1BodyDirection = 1;
		}
		if(C("movePlatform1")->y() > 115)
		{
			movePlatform1BodyDirection = -1;
		}
		movePlatform1Body->SetLinearVelocity(b2Vec2(0,3 * movePlatform1BodyDirection));
		if(C("movePlatform2")->x() < 1495)
		{
			movePlatform2BodyDirection = 1;
		}
		if(C("movePlatform2")->x() > 1645)
		{
			movePlatform2BodyDirection = -1;
		}
		movePlatform2Body->SetLinearVelocity(b2Vec2(3 * movePlatform2BodyDirection,0));
		if(playerBox->hitTestObject(C("redCheck")) && C("redCheck")->current_frame() == 1)
		{
			C("redCheck")->goto_and_stop(2);
			DestroyBody(redWallBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
			redCheckLevel = true;
		}
		if(playerBox->hitTestObject(C("blueCheck")) && C("blueCheck")->current_frame() == 1)
		{
			C("blueCheck")->goto_and_stop(2);
			DestroyBody(bluePlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
	}
};


// ---- Level_8
class Level_8 : public Level {
public:
	~Level_8() override { carSoundChannel.stop(); }
	bool killer2Up = false;
	b2Body *carBody = nullptr;
	bool killer3Up = false;
	b2Body *killer3Body = nullptr;
	b2Body *killer2Body = nullptr;
	bool killer1Up = false;
	b2Body *killSpuskBody = nullptr;
	b2Body *killSpusk2Body = nullptr;
	Channel carSoundChannel;
	b2Body *killer1Body = nullptr;
	Level_8(Library *lib) : Level(lib, "Levels.Level_8", 8) {

		id = 8;
		CreateBody("firstRampa","Polygon",0,defaultFriction,defaultRestitution,"[[[217,189],[247,270],[84,4],[102,11],[115,24],[127,37],[145,60],[174,100],[197,143]],[[247,270],[288,338.95],[0,480.95],[0,0],[68,0],[84,4]],[[288,338.95],[315.95,365.95],[0,480.95]],[[315.95,365.95],[348.95,380.95],[0,480.95]],[[348.95,380.95],[390.95,386.95],[478.95,480.95],[0,480.95]],[[478.95,354.95],[478.95,480.95],[428.95,378.95]],[[428.95,378.95],[478.95,480.95],[390.95,386.95]]]");
		CreateBody("pol","Polygon",0,defaultFriction,defaultRestitution,"[[[683,0],[683,34.05],[500,34.05],[0,0]],[[0,200.05],[0,0],[500,34.05],[500,200.05]]]");
		CreateBody("potolok1","Polygon",0,defaultFriction,defaultRestitution,"[[[198,0],[198,200.05],[0,200.05],[0,0]]]");
		CreateBody("potolok2","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[45,0],[45,200],[0,200]]]");
		CreateBody("potolok3","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[45,0],[45,200],[0,200]]]");
		CreateBody("potolok4","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[125,0],[125,200],[0,200]]]");
		killSpuskBody = CreateBody("killSpusk","Polygon",0,defaultFriction,defaultRestitution,"[[[954.95,494.95],[963.95,524.95],[874.95,514.95]],[[874.95,514.95],[963.95,524.95],[882.95,547.95],[792.95,547.95],[798.95,514.95]],[[182.95,26],[544.95,393.95],[522.95,419.95],[164,53.95],[115.95,0]],[[0,0],[115.95,0],[111,33.95],[0,33.95]],[[111,33.95],[115.95,0],[164,53.95]],[[544.95,393.95],[646.95,458.95],[522.95,419.95]],[[646.95,458.95],[798.95,514.95],[792.95,547.95],[632.95,491],[522.95,419.95]]]");
		carBody = CreateBody("car","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[98,40.75],[91.5,41.75],[91.5,39.25],[98,24.25]],[[62,0],[68,16.5],[65.75,17],[59.75,0]],[[68,16.5],[98,24.25],[65.75,26],[65.75,17]],[[17.25,0.5],[20.5,21.75],[13.5,28.5],[9.5,31.5],[0,0.5]],[[0,41.5],[0,0.5],[6.5,36.25],[5.5,41.5]],[[6.5,36.25],[0,0.5],[9.5,31.5]],[[13.5,28.5],[20.5,21.75],[17.25,27.5]],[[20.5,21.75],[33.25,26],[17.25,27.5]],[[33.25,26],[65.75,26],[21.25,27.5],[17.25,27.5]],[[21.25,27.5],[65.75,26],[25.5,28.5]],[[65.75,26],[98,24.25],[28.5,30.25],[25.5,28.5]],[[28.5,30.25],[98,24.25],[75.25,27.5],[30.75,32.75]],[[33.75,41.5],[33.5,39.25],[63.5,41.5]],[[33.5,39.25],[32.25,35.5],[63.5,41.5]],[[32.25,35.5],[30.75,32.75],[64.5,36.25],[63.5,41.5]],[[64.5,36.25],[30.75,32.75],[67.5,31.5]],[[67.5,31.5],[30.75,32.75],[71.5,28.5]],[[71.5,28.5],[30.75,32.75],[75.25,27.5]],[[75.25,27.5],[98,24.25],[79.25,27.5]],[[79.25,27.5],[98,24.25],[83.5,28.5]],[[83.5,28.5],[98,24.25],[86.5,30.25]],[[86.5,30.25],[98,24.25],[88.75,32.75]],[[88.75,32.75],[98,24.25],[90.25,35.5]],[[90.25,35.5],[98,24.25],[91.5,39.25]]]");
		killSpusk2Body = CreateBody("killSpusk2","Polygon",0,defaultFriction,defaultRestitution,"[[[290,76],[631.05,409.05],[275,105.95],[199,34]],[[0,0],[199,34],[191,65.95],[-6,34.95]],[[191,65.95],[199,34],[275,105.95]],[[275,105.95],[631.05,409.05],[618,439.95]],[[631.05,409.05],[717.05,457.05],[618,439.95]],[[717.05,457.05],[891.05,494.05],[882.95,523.95],[705.95,485.95],[618,439.95]],[[891.05,494.05],[965.05,494.05],[964.95,523.95],[882.95,523.95]],[[964.95,523.95],[965.05,494.05],[1049.05,468.05],[1057.95,493.95]]]");
		b2Body *_loc1_ = CreateBody("koleco1","Circle",defaultDensity,defaultFriction,defaultRestitution,"[23.3]");
		b2Body *_loc2_ = CreateBody("koleco2","Circle",defaultDensity,defaultFriction,defaultRestitution,"[23.3]");
		killer1Body = CreateBody("killer1","Polygon",10 * defaultDensity,defaultFriction,defaultRestitution,"[[[8.9,0],[34.9,0],[34.9,200],[22.2,218.5],[8.9,200]]]");
		killer2Body = CreateBody("killer2","Polygon",10 * defaultDensity,defaultFriction,defaultRestitution,"[[[8.9,0],[34.9,0],[34.9,200],[22.2,218.5],[8.9,200]]]");
		killer3Body = CreateBody("killer3","Polygon",10 * defaultDensity,defaultFriction,defaultRestitution,"[[[8.9,0],[34.9,0],[34.9,200],[22.2,218.5],[8.9,200]]]");
		CreateBody("finishPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[482.85,-107],[500.05,-107],[500.05,20],[482.85,0]],[[0,0],[482.85,0],[500.05,20],[0,20]]]");
		CreateBody("barier","Polygon",0,defaultFriction,defaultRestitution,"[[[24.75,0],[34.5,33.75],[0,33.75],[10,0]]]");
		b2RevoluteJointDef _loc3_;
		b2PrismaticJointDef _loc4_;
		_loc4_.Initialize(killer1Body,m_ground,killer1Body->GetWorldCenter(),b2Vec2(0,1));
		m_world->CreateJoint(&_loc4_);
		_loc4_.Initialize(killer2Body,m_ground,killer2Body->GetWorldCenter(),b2Vec2(0,1));
		m_world->CreateJoint(&_loc4_);
		_loc4_.Initialize(killer3Body,m_ground,killer3Body->GetWorldCenter(),b2Vec2(0,1));
		m_world->CreateJoint(&_loc4_);
		_loc3_.Initialize(carBody,_loc1_,b2Vec2((C("koleco1")->x() + 11.65) / m_physScale,(C("koleco1")->y() + 11.65) / m_physScale));
		m_world->CreateJoint(&_loc3_);
		_loc3_.Initialize(carBody,_loc2_,b2Vec2((C("koleco2")->x() + 11.65) / m_physScale,(C("koleco2")->y() + 11.65) / m_physScale));
		m_world->CreateJoint(&_loc3_);
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 1800 || myContactListener->has(killer1Body) || myContactListener->has(killer2Body) || myContactListener->has(killer3Body) || myContactListener->has(killSpuskBody) || myContactListener->has(killSpusk2Body))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(myContactListener->has(carBody))
		{
			if(soundIs && !carSoundChannel)
			{
			   carSoundChannel.play(snd.car, 0.8f, 0);
			}
		}
		if(!soundIs)
		{
			if(carSoundChannel)
			{
			   carSoundChannel.stop();
			   
			}
		}
		if(C("killer1")->y() > 70)
		{
			killer1Up = true;
		}
		if(C("killer1")->y() < -4)
		{
			killer1Up = false;
		}
		if(killer1Up)
		{
			killer1Body->SetLinearVelocity(b2Vec2(0,-4));
		}
		if(C("killer2")->y() > 70)
		{
			killer2Up = true;
		}
		if(C("killer2")->y() < -4)
		{
			killer2Up = false;
		}
		if(killer2Up)
		{
			killer2Body->SetLinearVelocity(b2Vec2(0,-4));
		}
		if(C("killer3")->y() > 70)
		{
			killer3Up = true;
		}
		if(C("killer3")->y() < -4)
		{
			killer3Up = false;
		}
		if(killer3Up)
		{
			killer3Body->SetLinearVelocity(b2Vec2(0,-4));
		}
	}
};


// ---- Level_9
class Level_9 : public Level {
public:
	b2Body *firstCrankBody = nullptr;
	int greenPlatformBodyDirection = 1;
	int killRollBallDirection = 1;
	b2Body *boomCrankBody = nullptr;
	b2Body *greenPlatformBody = nullptr;
	b2Body *killRollBallBody = nullptr;
	Level_9(Library *lib) : Level(lib, "Levels.Level_9", 9) {

		id = 9;
		firstCrankBody = CreateBody("firstCrank","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[6.8,-7.65],[6.8,7.35],[-73.2,7.35],[-73.2,-7.65]]]");
		b2Body *_loc1_ = CreateBody("secondCrank","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[7.2,-6.6],[7.2,8.4],[-142.8,8.4],[-142.8,-6.6]]]");
		boomCrankBody = CreateBody("boomCrank","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[5,-15],[5,15],[-53.5,15],[-64.25,-0.25],[-53.5,-15]]]");
		CreateBody("firstBigPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[1327.45,378.95],[1327.45,400.95],[0,400.95],[1121.45,378.95]],[[1121.45,361.95],[1121.45,378.95],[1103.9,361.9]],[[1103.9,342.9],[1103.9,361.9],[1085.9,342.9]],[[1085.9,323.95],[1085.9,342.9],[1067.9,323.95]],[[1085.9,342.9],[1103.9,361.9],[953.4,251.95],[1067.9,323.95]],[[1067.9,304.95],[1067.9,323.95],[1049.9,304.95]],[[1049.9,281.95],[1049.9,304.95],[1029.05,281.95]],[[1029.05,281.95],[1049.9,304.95],[953.4,251.95],[1001.6,251.95]],[[1049.9,304.95],[1067.9,323.95],[953.4,251.95]],[[1103.9,361.9],[1121.45,378.95],[953.4,281.95],[953.4,251.95]],[[953.4,281.95],[1121.45,378.95],[896.9,281.95]],[[896.9,281.95],[1121.45,378.95],[850.9,280.95]],[[850.9,280.95],[1121.45,378.95],[800.9,273.95]],[[800.9,273.95],[1121.45,378.95],[0,400.95],[777.95,266.95]],[[441.95,57],[458.95,117],[190,46]],[[458.95,117],[755.95,257.95],[190,46]],[[755.95,257.95],[777.95,266.95],[0,400.95],[0,0],[190,46]],[[196,20],[190,46],[0,0]]]");
		greenPlatformBody = CreateBody("greenPlatform","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[49,-5],[49,5],[-49,5],[-49,-5]]]");
		b2Body *_loc2_ = CreateBody("lowPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[-581.95,-109.1],[-522.95,-109.1],[-522.95,-9],[-705.95,-35]],[[-795.95,-35],[-705.95,-35],[-522.95,-9],[-795.95,-9]]]");
		b2Body *_loc3_ = CreateBody("low2Platform","Polygon",0,defaultFriction,defaultRestitution,"[[[286.95,-10.95],[399.95,-10.95],[286.95,14.05]],[[262.95,14.05],[286.95,14.05],[262.95,37.05]],[[286.95,14.05],[399.95,-10.95],[262.95,37.05]],[[239.95,37.05],[262.95,37.05],[239.95,59.05]],[[262.95,37.05],[399.95,-10.95],[239.95,59.05]],[[215,59.05],[239.95,59.05],[215,82]],[[239.95,59.05],[399.95,-10.95],[399.95,113],[215,82]],[[-399.95,-112.95],[-288,-112.95],[-318,-13],[-399.95,-13]],[[-288,-112.95],[-288,82],[-318,113],[-318,-13]],[[-288,82],[215,82],[399.95,113],[-318,113]]]");
		CreateBody("upPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[163,-58],[163,-26],[29,1.5],[-162.95,-58]],[[-162.95,47],[-162.95,-58],[29,1.5],[29,58],[-150.95,58]]]");
		CreateBody("middlePlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[-48.6,-81.9],[-48.6,-26.05],[-96,81.9],[-96,-81.9]],[[-96,81.9],[-48.6,-26.05],[96,-9.05],[96,81.9]]]");
		CreateBody("finishPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[-58,-12.5],[58,-12.5],[58,12.5],[-58,12.5]]]");
		b2Body *_loc4_ = CreateBody("bridgeElement1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc5_ = CreateBody("bridgeElement2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc6_ = CreateBody("bridgeElement3","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc7_ = CreateBody("bridgeElement4","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc8_ = CreateBody("bridgeElement5","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc9_ = CreateBody("bridgeElement6","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc10_ = CreateBody("bridgeElement7","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc11_ = CreateBody("bridgeElement8","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc12_ = CreateBody("bridgeElement9","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		b2Body *_loc13_ = CreateBody("bridgeElement10","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-4],[56,-4],[56,4],[-4,4]]]");
		killRollBallBody = CreateBody("killRollBall","Circle",defaultDensity,defaultFriction,defaultRestitution,"[50]");
		b2Body *_loc14_ = CreateBody("jumpBall1","Circle",defaultDensity,defaultFriction,defaultRestitution,"[75]");
		b2Body *_loc15_ = CreateBody("jumpBall2","Circle",defaultDensity,defaultFriction,defaultRestitution,"[75]");
		b2Body *_loc16_ = CreateBody("jumpBall3","Circle",defaultDensity,defaultFriction,defaultRestitution,"[75]");
		b2DistanceJointDef _loc17_;
		b2RevoluteJointDef _loc18_;
		b2PrismaticJointDef _loc19_;
		_loc19_.Initialize(greenPlatformBody,m_ground,greenPlatformBody->GetWorldCenter(),b2Vec2(1,0));
		m_world->CreateJoint(&_loc19_);
		_loc18_.Initialize(_loc2_,_loc4_,_loc4_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc4_,_loc5_,_loc5_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc5_,_loc6_,_loc6_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc6_,_loc7_,_loc7_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc7_,_loc8_,_loc8_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc8_,_loc9_,_loc9_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc9_,_loc10_,_loc10_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc10_,_loc11_,_loc11_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc11_,_loc12_,_loc12_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc12_,_loc13_,_loc13_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(_loc13_,_loc3_,b2Vec2(_loc13_->GetPosition().x + 50 / m_physScale,_loc13_->GetPosition().y));
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(firstCrankBody,m_ground,firstCrankBody->GetPosition());
		_loc18_.motorSpeed = 1.8 * b2_pi;
		_loc18_.maxMotorTorque = 5000;
		_loc18_.enableMotor = true;
		m_world->CreateJoint(&_loc18_);
		_loc18_.enableMotor = false;
		_loc18_.Initialize(_loc1_,firstCrankBody,_loc1_->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc18_.Initialize(boomCrankBody,_loc1_,boomCrankBody->GetPosition());
		m_world->CreateJoint(&_loc18_);
		_loc19_.Initialize(boomCrankBody,m_ground,boomCrankBody->GetWorldCenter(),b2Vec2(1,0));
		m_world->CreateJoint(&_loc19_);
		_loc17_.Initialize(_loc14_,m_ground,b2Vec2(2236 / m_physScale,63 / m_physScale),b2Vec2(2172 / m_physScale,-56 / m_physScale));
		m_world->CreateJoint(&_loc17_);
		_loc17_.Initialize(_loc15_,m_ground,b2Vec2(2370 / m_physScale,63 / m_physScale),b2Vec2(2435 / m_physScale,-56 / m_physScale));
		m_world->CreateJoint(&_loc17_);
		_loc17_.Initialize(_loc16_,m_ground,b2Vec2(2761 / m_physScale,63 / m_physScale),b2Vec2(2698 / m_physScale,-56 / m_physScale));
		m_world->CreateJoint(&_loc17_);
		C("greenCheck1")->stop();
		C("greenCheck2")->stop();
		C("greenCheck3")->stop();
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 530 || myContactListener->has(killRollBallBody) || myContactListener->has(boomCrankBody))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(C("greenPlatform")->x() < 55)
		{
			greenPlatformBodyDirection = 1;
		}
		if(C("greenPlatform")->x() > 387)
		{
			greenPlatformBodyDirection = -1;
		}
		greenPlatformBody->SetLinearVelocity(b2Vec2(2 * greenPlatformBodyDirection,0));
		if(playerBox->hitTestObject(C("greenCheck1")) && C("greenCheck1")->current_frame() == 1)
		{
			C("greenCheck1")->goto_and_stop(2);
			DestroyBody(greenPlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
		if(playerBox->hitTestObject(C("greenCheck2")) && C("greenCheck2")->current_frame() == 1)
		{
			C("greenCheck2")->goto_and_stop(2);
			DestroyBody(greenPlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
		if(playerBox->hitTestObject(C("greenCheck3")) && C("greenCheck3")->current_frame() == 1)
		{
			C("greenCheck3")->goto_and_stop(2);
			DestroyBody(greenPlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
		if(C("killRollBall")->x() < 740)
		{
			killRollBallDirection = 1;
		}
		if(C("killRollBall")->x() > 1200)
		{
			killRollBallDirection = -1;
		}
		killRollBallBody->SetAngularVelocity(5 * killRollBallDirection);
	}
};


// ---- Level_10
class Level_10 : public Level {
public:
	b2PrismaticJoint *jumpPlatform3Joint = nullptr;
	b2Body *jumpPlatform1Body = nullptr;
	b2Body *jumpPlatform2Body = nullptr;
	b2PrismaticJoint *jumpPlatform1Joint = nullptr;
	b2Body *cube1Body = nullptr;
	b2Body *cube2Body = nullptr;
	b2Body *cube3Body = nullptr;
	b2Body *roundBlockBody = nullptr;
	b2Body *jumpPlatform3Body = nullptr;
	b2PrismaticJoint *jumpPlatform2Joint = nullptr;
	Level_10(Library *lib) : Level(lib, "Levels.Level_10", 10) {

		b2PrismaticJointDef _loc1_;
		b2RevoluteJointDef _loc2_;
		id = 10;
		CreateBody("firstPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[112,0],[112,20],[0,20],[0,0]]]");
		CreateBody("barierPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[610,0],[610,20],[0,20],[0,0]]]");
		CreateBody("firstBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[23.5,0],[20,3.55],[0,3.55],[-3.75,0]],[[0,3.55],[20,3.55],[20,30],[0,30]]]");
		CreateBody("secondBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[23.5,0],[20,4],[0,3.75],[-3.5,0]],[[0,3.75],[20,4],[20,50],[0,50]]]");
		CreateBody("thirdBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[23.5,0],[20,3.75],[0,4],[-3.75,0]],[[0,4],[20,3.75],[20,70],[0,70]]]");
		CreateBody("forthBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[27.25,0],[23.75,4.8],[3.75,5.15],[0,0]],[[3.75,5.15],[23.75,4.8],[23.75,90],[3.75,90]]]");
		jumpPlatform1Body = CreateBody("jumpPlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		jumpPlatform2Body = CreateBody("jumpPlatform2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		jumpPlatform3Body = CreateBody("jumpPlatform3","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		CreateBody("afterJump","Polygon",0,defaultFriction,defaultRestitution,"[[[301.45,-0.25],[372.45,-0.25],[301.45,20.25],[232.95,30]],[[71,0],[138.95,30],[71,20.5],[0,0]],[[0,20.5],[0,0],[71,20.5]],[[71,20.5],[138.95,30],[139.45,50]],[[138.95,30],[232.95,30],[232.95,50],[139.45,50]],[[232.95,50],[232.95,30],[301.45,20.25]],[[372.45,20.25],[301.45,20.25],[372.45,-0.25]]]");
		cube1Body = CreateBody("cube1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-50,50],[-50,-50],[50,-50],[50,50]]]");
		cube2Body = CreateBody("cube2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-50,50],[-50,-50],[50,-50],[50,50]]]");
		cube3Body = CreateBody("cube3","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-50,50],[-50,-50],[50,-50],[50,50]]]");
		CreateBody("mainRampa","Polygon",0,defaultFriction,defaultRestitution,"[[[1285.9,164.95],[1287.9,174.45],[1276.4,177.95],[1282.9,153.95]],[[1287.9,174.45],[1290.9,182.45],[1276.4,177.95]],[[1290.9,182.45],[1294.9,189.45],[1276.4,177.95]],[[1294.9,189.45],[1298.4,193.45],[1271.4,188.95],[1276.4,177.95]],[[1298.4,193.45],[1303.4,196.45],[1265.9,194.95],[1271.4,188.95]],[[1265.9,194.95],[1303.4,196.45],[1257.9,198.95]],[[1257.9,198.95],[1303.4,196.45],[1309.65,199.2],[1243.95,200.95]],[[434.45,165.5],[436.45,175],[424.95,178.5],[431.45,154.5]],[[436.45,175],[439.45,183],[424.95,178.5]],[[439.45,183],[443.45,190],[424.95,178.5]],[[443.45,190],[446.95,194],[419.95,189.5],[424.95,178.5]],[[446.95,194],[451.95,197],[419.95,189.5]],[[451.95,197],[458.2,199.75],[414.45,195.5],[419.95,189.5]],[[414.45,195.5],[458.2,199.75],[406.45,199.5]],[[458.2,199.75],[476.2,200.95],[392.5,201.5],[406.45,199.5]],[[476.2,200.95],[1243.95,200.95],[1388.9,223],[0,223],[392.5,201.5]],[[161.5,109.5],[183,148.5],[103.95,39],[140.95,78.95],[150.5,91.5]],[[183,148.5],[192,163],[58,4],[76,14],[103.95,39]],[[192,163],[202,175],[0,223],[0,0],[42,0],[58,4]],[[202,175],[215.5,186.5],[0,223]],[[215.5,186.5],[236,196.5],[0,223]],[[236,196.5],[256,201.5],[0,223]],[[256,201.5],[392.5,201.5],[0,223]],[[1388.9,223],[1243.95,200.95],[1327.4,200.4],[1388.9,200.4]],[[1327.4,200.4],[1243.95,200.95],[1309.65,199.2]]]");
		CreateBody("goBall","Circle",defaultDensity / 2,defaultFriction,defaultRestitution,"[80]");
		roundBlockBody = CreateBody("roundBlock","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[127.3,26.5],[122,33.3],[107,20.8],[109.7,12.85]],[[84.2,2.4],[109.7,12.85],[82,10.3],[54,0]],[[24.95,6.5],[54,0],[27.5,13.8],[0,21.7]],[[3.75,28.05],[0,21.7],[27.5,13.8]],[[27.5,13.8],[54,0],[54.5,8.3]],[[54.5,8.3],[54,0],[82,10.3]],[[82,10.3],[109.7,12.85],[107,20.8]]]");
		_loc1_ = b2PrismaticJointDef();
		_loc2_ = b2RevoluteJointDef();
		_loc1_.Initialize(jumpPlatform1Body,m_ground,jumpPlatform1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.lowerTranslation = 0;
		_loc1_.upperTranslation = 1;
		_loc1_.enableLimit = true;
		_loc1_.maxMotorForce = 0;
		_loc1_.motorSpeed = 200;
		_loc1_.enableMotor = true;
		jumpPlatform1Joint = (b2PrismaticJoint *)m_world->CreateJoint(&_loc1_);
		_loc1_.Initialize(jumpPlatform2Body,m_ground,jumpPlatform2Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.lowerTranslation = 0;
		_loc1_.upperTranslation = 1;
		_loc1_.enableLimit = true;
		_loc1_.maxMotorForce = 0;
		_loc1_.motorSpeed = 200;
		_loc1_.enableMotor = true;
		jumpPlatform2Joint = (b2PrismaticJoint *)m_world->CreateJoint(&_loc1_);
		_loc1_.Initialize(jumpPlatform3Body,m_ground,jumpPlatform3Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.lowerTranslation = 0;
		_loc1_.upperTranslation = 1;
		_loc1_.enableLimit = true;
		_loc1_.maxMotorForce = 0;
		_loc1_.motorSpeed = 200;
		_loc1_.enableMotor = true;
		jumpPlatform3Joint = (b2PrismaticJoint *)m_world->CreateJoint(&_loc1_);
		_loc2_.Initialize(cube1Body,m_ground,cube1Body->GetPosition());
		_loc2_.motorSpeed = 0.3 * b2_pi;
		_loc2_.maxMotorTorque = 5000;
		_loc2_.enableMotor = true;
		m_world->CreateJoint(&_loc2_);
		_loc2_.Initialize(cube2Body,m_ground,cube2Body->GetPosition());
		_loc2_.motorSpeed = -0.3 * b2_pi;
		_loc2_.maxMotorTorque = 5000;
		_loc2_.enableMotor = true;
		m_world->CreateJoint(&_loc2_);
		_loc2_.Initialize(cube3Body,m_ground,cube3Body->GetPosition());
		_loc2_.motorSpeed = 0.3 * b2_pi;
		_loc2_.maxMotorTorque = 5000;
		_loc2_.enableMotor = true;
		m_world->CreateJoint(&_loc2_);
		_loc2_.Initialize(roundBlockBody,m_ground,b2Vec2(-675 / m_physScale,-152 / m_physScale));
		_loc2_.motorSpeed = -0.9 * b2_pi;
		_loc2_.maxMotorTorque = 5000;
		_loc2_.enableMotor = true;
		m_world->CreateJoint(&_loc2_);
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 500 || myContactListener->has(roundBlockBody))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(myContactListener->has(jumpPlatform1Body))
		{
			jumpPlatform1Joint->SetMaxMotorForce(150);
			if(soundIs && !jumpPlatformSoundChannel)
			{
			   jumpPlatformSoundChannel.play(snd.jumpPlatform);
			}
		}
		else
		{
			jumpPlatform1Joint->SetMaxMotorForce(0);
		}
		if(myContactListener->has(jumpPlatform2Body))
		{
			jumpPlatform2Joint->SetMaxMotorForce(150);
			if(soundIs && !jumpPlatformSoundChannel)
			{
			   jumpPlatformSoundChannel.play(snd.jumpPlatform);
			}
		}
		else
		{
			jumpPlatform2Joint->SetMaxMotorForce(0);
		}
		if(myContactListener->has(jumpPlatform3Body))
		{
			jumpPlatform3Joint->SetMaxMotorForce(150);
			if(soundIs && !jumpPlatformSoundChannel)
			{
			   jumpPlatformSoundChannel.play(snd.jumpPlatform);
			}
		}
		else
		{
			jumpPlatform3Joint->SetMaxMotorForce(0);
		}
	}
};


// ---- Level_11
class Level_11 : public Level {
public:
	~Level_11() override { trainSoundChannel.stop(); }
	b2RevoluteJoint *kolesoTrain1Joint = nullptr;
	Channel trainSoundChannel;
	std::vector<std::vector<b2Body *>> kolesoBody;
	std::vector<b2Body *> vagonBody;
	b2Body *kolesoTrain1Body = nullptr;
	static constexpr float transformTrainSound = 0.5f;
	std::vector<b2Body *> killBrevno;
	std::vector<b2Body *> killStarBody;
	b2Body *killRotateBody = nullptr;
	int trainSoundTimerFrames = 0, trainSoundTimerCount = 0; // Timer(10000, 2)
	b2Body *kolesoTrain2Body = nullptr;
	b2RevoluteJoint *kolesoTrain2Joint = nullptr;
	b2Body *killCeil1Body = nullptr;
	b2Body *trainBody = nullptr;
	Level_11(Library *lib) : Level(lib, "Levels.Level_11", 11) {

		int _loc1_ = 0;
		id = 11;
		CreateBody("levelAim","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[7.9,12.9],[15.65,30.15],[-9.6,30.15],[-0.35,12.9]]]");
		trainBody = CreateBody("train","Polygon",5 * defaultDensity,defaultFriction,defaultRestitution,"[[[23.75,-21.05],[23.75,-9.3],[3.35,-1.2],[3.35,-21.05]],[[0.45,-2.6],[3.35,-1.2],[3.35,1.3],[0.45,2.9]],[[3.35,-1.2],[23.75,-9.3],[3.35,1.3]],[[3.35,1.3],[23.75,-9.3],[41.75,-9.3],[46.15,-9.2],[58,2.35],[61.75,6.35],[3.35,6.35]],[[58,-9.2],[58,2.35],[46.15,-9.2]],[[47.25,-15.9],[46.15,-9.2],[41.75,-9.3],[40,-15.9]]]");
		kolesoTrain1Body = CreateBody("kolesoTrain1","Circle",defaultDensity,defaultFriction,defaultRestitution,"[8]");
		kolesoTrain2Body = CreateBody("kolesoTrain2","Circle",defaultDensity,defaultFriction,defaultRestitution,"[8]");
		_loc1_ = 1;
		while(_loc1_ <= 11)
		{
			switch(_loc1_)
			{
			   case 3:
			   case 4:
			   case 5:
			   case 9:
			      vagonBody.push_back(CreateBody(std::string("vagon") + std::to_string(_loc1_),"Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-71.35,-20.45],[-3.4,-20.5],[-3.4,5.6],[-71.35,5.6]]]"));
			      break;
			   default:
			      vagonBody.push_back(CreateBody(std::string("vagon") + std::to_string(_loc1_),"Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-71.35,-20.45],[-66.4,-20.45],[-71.35,-1.2]],[[-74.15,-2.8],[-71.35,-1.2],[-71.35,1.05],[-74.15,2.7]],[[-71.35,-1.2],[-66.4,-20.45],[-71.35,1.05]],[[-71.35,1.05],[-66.4,-20.45],[-66.4,1],[-71.35,5.6]],[[-3.4,5.6],[-71.35,5.6],[-66.4,1],[-8.15,1],[-3.4,1.05]],[[-0.6,2.7],[-3.4,1.05],[-3.4,-1.2],[-0.6,-2.8]],[[-3.4,-1.2],[-3.4,1.05],[-3.4,-20.5]],[[-3.4,-20.5],[-3.4,1.05],[-8.15,1],[-8.15,-20.5]]]"));
			}
			kolesoBody.push_back({});
			kolesoBody[_loc1_ - 1].push_back(CreateBody(std::string("koleso_") + std::to_string(_loc1_) + "_1","Circle",defaultDensity,defaultFriction,defaultRestitution,"[8]"));
			kolesoBody[_loc1_ - 1].push_back(CreateBody(std::string("koleso_") + std::to_string(_loc1_) + "_2","Circle",defaultDensity,defaultFriction,defaultRestitution,"[8]"));
			_loc1_++;
		}
		CreateBody("platform","Polygon",0,defaultFriction,defaultRestitution,"[[[2658.9,-33.95],[2857.8,-33.95],[3289.85,0],[2100.95,0]],[[0,0],[2100.95,0],[3718.9,7.95],[3650,20],[0,20]],[[3793,80.7],[3777.9,60.65],[3808.7,69.5]],[[3777.9,60.65],[3755.7,40.8],[3791.3,45.7],[3808.7,69.5]],[[3755.7,40.8],[3714.1,28.3],[3762.1,21.5],[3791.3,45.7]],[[3714.1,28.3],[3650,20],[3718.9,7.95],[3762.1,21.5]],[[3655.75,0],[3718.9,7.95],[3289.85,0]],[[3718.9,7.95],[2100.95,0],[3289.85,0]]]");
		CreateBody("ceil1","Polygon",0,defaultFriction,defaultRestitution,"[[[659.95,0],[659.95,20],[0,20],[0,0]]]");
		killCeil1Body = CreateBody("killCeil1","Polygon",0,defaultFriction,defaultRestitution,"[[[250,5],[250,20],[37,14.15],[16.05,12.95],[0,5]],[[0,20],[0,5],[16.05,12.95],[9.1,27.5]],[[22.4,20],[16.05,12.95],[22.4,17]],[[29.35,32.6],[22.4,17],[37,14.15]],[[22.4,17],[16.05,12.95],[37,14.15]],[[48.9,35.5],[37,14.15],[53.15,26.1]],[[57.25,29.5],[53.15,26.1],[62.15,15.75]],[[53.15,26.1],[37,14.15],[62.15,15.75]],[[37,14.15],[250,20],[111.05,16.95],[62.15,15.75]],[[71.25,26.5],[62.15,15.75],[84.5,17.3]],[[91.5,34.55],[84.5,17.3],[95.75,23.8]],[[102.65,32.65],[95.75,23.8],[111.05,16.95]],[[95.75,23.8],[84.5,17.3],[111.05,16.95]],[[84.5,17.3],[62.15,15.75],[111.05,16.95]],[[118,28.2],[111.05,16.95],[121.5,23.8]],[[125.75,37.1],[121.5,23.8],[137,20]],[[121.5,23.8],[111.05,16.95],[137,20]],[[142.45,29],[137,20],[148.75,20]],[[137,20],[111.05,16.95],[148.75,20]],[[153.65,34],[148.75,20],[166.25,20],[161.45,40.4]],[[148.75,20],[111.05,16.95],[166.25,20]],[[173.2,35.5],[166.25,20],[179.2,27.25],[179.2,39.8]],[[184.3,33.15],[179.2,27.25],[189.95,23.5]],[[179.2,27.25],[166.25,20],[189.95,23.5]],[[199.15,39.45],[189.95,23.5],[209.9,20]],[[189.95,23.5],[166.25,20],[209.9,20]],[[166.25,20],[111.05,16.95],[209.9,20]],[[111.05,16.95],[250,20],[209.9,20]],[[209.9,20],[250,20],[232.15,31],[219.3,31]],[[242.3,39],[235.55,20],[250,20]],[[235.55,20],[250,20],[232.15,31]]]");
		CreateBody("ceil2_1","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,10],[0,10],[0,0]]]");
		CreateBody("ceil2_2","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,10],[0,10],[0,0]]]");
		killRotateBody = CreateBody("killRotate","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[5,-40],[5,40],[-5,40],[-5,-40]]]");
		_loc1_ = 0;
		while(_loc1_ < 3)
		{
			killStarBody.push_back(CreateBody(std::string("killStar") + std::to_string(_loc1_),"Circle",defaultDensity,defaultFriction,defaultRestitution,"[40]"));
			_loc1_++;
		}
		_loc1_ = 0;
		while(_loc1_ < 4)
		{
			killBrevno.push_back(CreateBody(std::string("killBrevno") + std::to_string(_loc1_),"Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[52.75,0],[52.75,3],[0,3],[0,0]]]"));
			_loc1_++;
		}
		CreateBody("triangle","Polygon",0,defaultFriction,defaultRestitution,"[[[0,40],[185,0],[187,27]]]");
		CreateBody("upCeil","Polygon",0,defaultFriction,defaultRestitution,"[[[-30.5,34.5],[-13.5,13.05],[0,36],[-30.5,38.5]],[[0,36],[-13.5,13.05],[175,24]],[[175,24],[-13.5,13.05],[174.95,0],[389,0],[602.45,18.6],[390.95,24]],[[621.45,41.5],[390.95,24],[602.45,18.6],[621.45,36.65]]]");
		b2DistanceJointDef _loc2_;
		b2RevoluteJointDef _loc3_;
		_loc3_.Initialize(killRotateBody,m_ground,killRotateBody->GetPosition());
		_loc3_.motorSpeed = -b2_pi;
		_loc3_.maxMotorTorque = 5000;
		_loc3_.enableMotor = true;
		m_world->CreateJoint(&_loc3_);
		_loc1_ = 0;
		while(_loc1_ < 3)
		{
			_loc3_.Initialize(killStarBody[_loc1_],m_ground,b2Vec2(killStarBody[_loc1_]->GetPosition().x + 20 / m_physScale,killStarBody[_loc1_]->GetPosition().y + 20 / m_physScale));
			_loc3_.motorSpeed = -5 * b2_pi;
			_loc3_.maxMotorTorque = 5000;
			_loc3_.enableMotor = true;
			m_world->CreateJoint(&_loc3_);
			_loc1_++;
		}
		_loc3_.Initialize(trainBody,kolesoTrain1Body,b2Vec2(kolesoTrain1Body->GetPosition().x + 4 / m_physScale,kolesoTrain1Body->GetPosition().y + 4 / m_physScale));
		_loc3_.motorSpeed = 7 * b2_pi;
		_loc3_.maxMotorTorque = 5000;
		_loc3_.enableMotor = true;
		kolesoTrain1Joint = (b2RevoluteJoint *)m_world->CreateJoint(&_loc3_);
		_loc3_.Initialize(trainBody,kolesoTrain2Body,b2Vec2(kolesoTrain2Body->GetPosition().x + 4 / m_physScale,kolesoTrain2Body->GetPosition().y + 4 / m_physScale));
		_loc3_.motorSpeed = 7 * b2_pi;
		_loc3_.maxMotorTorque = 5000;
		_loc3_.enableMotor = true;
		kolesoTrain2Joint = (b2RevoluteJoint *)m_world->CreateJoint(&_loc3_);
		_loc3_.enableMotor = false;
		_loc1_ = 1;
		while(_loc1_ <= 11)
		{
			_loc3_.Initialize(vagonBody[_loc1_ - 1],kolesoBody[_loc1_ - 1][0],b2Vec2(kolesoBody[_loc1_ - 1][0]->GetPosition().x + 4 / m_physScale,kolesoBody[_loc1_ - 1][0]->GetPosition().y + 4 / m_physScale));
			m_world->CreateJoint(&_loc3_);
			_loc3_.Initialize(vagonBody[_loc1_ - 1],kolesoBody[_loc1_ - 1][1],b2Vec2(kolesoBody[_loc1_ - 1][1]->GetPosition().x + 4 / m_physScale,kolesoBody[_loc1_ - 1][1]->GetPosition().y + 4 / m_physScale));
			m_world->CreateJoint(&_loc3_);
			_loc1_++;
		}
		_loc2_.Initialize(trainBody,vagonBody[0],trainBody->GetPosition(),vagonBody[0]->GetPosition());
		m_world->CreateJoint(&_loc2_);
		_loc1_ = 1;
		while(_loc1_ <= 10)
		{
			_loc2_.Initialize(vagonBody[_loc1_ - 1],vagonBody[_loc1_ - 1 + 1],b2Vec2(vagonBody[_loc1_ - 1]->GetPosition().x - 75 / m_physScale,vagonBody[_loc1_ - 1]->GetPosition().y),b2Vec2(vagonBody[_loc1_ - 1 + 1]->GetPosition().x,vagonBody[_loc1_ - 1 + 1]->GetPosition().y));
			m_world->CreateJoint(&_loc2_);
			_loc1_++;
		}
	}
	static b2Body *at(const std::vector<b2Body *> &v, size_t i) { return i < v.size() ? v[i] : nullptr; }
	void onTimerSoundHandler() {
		if (soundIs) trainSoundChannel.play(snd.train);
		if (trainSoundChannel) trainSoundChannel.volume(transformTrainSound);
	}
	void Update() override {

		Level::Update();
		// trainSoundTimer: 10 s at the game's 31 frames a second, twice
		if (trainSoundTimerCount < 2 && ++trainSoundTimerFrames >= 310) {
			trainSoundTimerFrames = 0;
			trainSoundTimerCount++;
			onTimerSoundHandler();
		}
		if(playerBox->y() > 500 || myContactListener->has(killCeil1Body) || myContactListener->has(killRotateBody) || myContactListener->has(at(killStarBody, 0)) || myContactListener->has(at(killStarBody, 1)) || myContactListener->has(at(killStarBody, 2)) || myContactListener->has(at(killStarBody, 3)) || myContactListener->has(at(killStarBody, 4)) || myContactListener->has(at(killStarBody, 5)) || myContactListener->has(at(killBrevno, 0)) || myContactListener->has(at(killBrevno, 1)) || myContactListener->has(at(killBrevno, 2)) || myContactListener->has(at(killBrevno, 3)))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
	}
};


// ---- Level_12
class Level_12 : public Level {
public:
	int killStarDirection = 1;
	b2Body *killStarBody = nullptr;
	b2Body *boxStarBody = nullptr;
	Level_12(Library *lib) : Level(lib, "Levels.Level_12", 12) {

		id = 12;
		if(true) // KingAPI.isHome: this edition plays all 17 levels
		{
			C("kingLogo")->visible = false;
			C("fiveMoreLevelsText")->visible = false;
		}
		b2FilterData _loc1_;
		_loc1_.groupIndex = -1;
		CreateBody("steps","Polygon",0,defaultFriction,defaultRestitution,"[[[256,0],[256,18],[164,18],[138,0]],[[112,18],[138,18],[164,106],[112,37]],[[87,37],[112,37],[164,106],[87,55]],[[62,55],[87,55],[62,72]],[[38.5,72],[62,72],[38.5,88.5]],[[62,72],[87,55],[164,106],[38.5,88.5]],[[0,88.5],[38.5,88.5],[164,106],[0,106]],[[138,18],[138,0],[164,18],[164,106]]]");
		b2Body *_loc2_ = CreateBody("mainPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[1962.2,0],[1962.2,18.05],[1817.45,7.75],[1817.45,0]],[[1817.45,7.75],[1962.2,18.05],[1799.45,15.75],[1799.45,7.75]],[[1799.45,15.75],[1962.2,18.05],[1883.2,18.05],[1779.95,15.75]],[[1761.2,24],[1779.95,24],[1761.2,31.5]],[[1741.95,31.5],[1761.2,31.5],[1741.95,39.25]],[[1761.2,31.5],[1779.95,24],[1883.2,193.25],[1741.95,39.25]],[[1431.65,39.25],[1741.95,39.25],[1883.2,193.25],[1431.65,127.4]],[[884.25,127.4],[1431.65,127.4],[1883.2,193.25],[884.25,168.2]],[[533,127.2],[533,168.2],[511.5,168.25],[511.5,127.2]],[[533,168.2],[884.25,168.2],[1883.2,193.25],[0,193.25],[511.5,168.25]],[[0,168.25],[511.5,168.25],[0,193.25]],[[1779.95,24],[1779.95,15.75],[1883.2,18.05],[1883.2,193.25]]]");
		b2Shape *_loc3_ = _loc2_->GetShapeList();
		while(_loc3_)
		{
			_loc3_->SetFilterData(_loc1_);
			m_world->Refilter(_loc3_);
			_loc3_ = _loc3_->GetNext();
		}
		CreateBody("boxPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[100,0],[100,18],[0,18],[0,0]]]");
		int _loc4_ = 0;
		while(_loc4_ < 3)
		{
			CreateBody(std::string("box") + std::to_string(_loc4_),"Polygon",defaultDensity / 5,defaultFriction,defaultRestitution,"[[[20,0],[20,20],[0,20],[0,0]]]");
			_loc4_++;
		}
		CreateBody("ceil","Polygon",0,defaultFriction,defaultRestitution,"[[[184,0],[184,140.25],[0,140.25],[0,0]]]");
		CreateBody("bigBox","Polygon",defaultDensity / 8,defaultFriction,defaultRestitution,"[[[0,0],[40,0],[40,40],[0,40]]]");
		killStarBody = CreateBody("killStar","Circle",defaultDensity,defaultFriction,defaultRestitution,"[40]");
		killStarBody->GetShapeList()->SetFilterData(_loc1_);
		m_world->Refilter(killStarBody->GetShapeList());
		b2Body *_loc5_ = CreateBody("rampa","Polygon",0,0.1,defaultRestitution,"[[[11.6,-14.25],[11.6,-8.2],[5.6,-8.2],[0,-14.25]],[[435.5,84.5],[354.5,64.5],[451,87.5]],[[354.5,64.5],[210.95,30],[505.5,94],[483.5,92.5],[451,87.5]],[[210.95,30],[157.95,18],[450,81.5],[505.5,94]],[[996,70.6],[1015,70.6],[1009,76.6],[996,76.6]],[[1015,70.6],[1015,94],[1009,88.5],[1009,76.6]],[[1015,94],[505.5,94],[507.5,88.5],[1009,88.5]],[[507.5,88.5],[505.5,94],[483,86.5]],[[483,86.5],[505.5,94],[450,81.5]],[[450,81.5],[157.95,18],[420,74.5]],[[420,74.5],[157.95,18],[211,23.5],[353.5,57.5]],[[157.95,18],[110,12],[158,11.5],[211,23.5]],[[110,12],[58.75,7],[110,5.5],[158,11.5]],[[58.75,7],[0,7],[5.6,0],[58.75,0],[110,5.5]],[[0,7],[0,-14.25],[5.6,-8.2],[5.6,0]]]");
		b2Body *_loc6_ = CreateBody("roll1","Circle",defaultDensity,0.1,defaultRestitution,"[8]");
		b2Body *_loc7_ = CreateBody("roll2","Circle",defaultDensity,0.1,defaultRestitution,"[8]");
		b2Body *_loc8_ = CreateBody("goPlat","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[5.45,0.75],[5.45,10.1],[0,15.75],[0,0.75]],[[5.45,10.1],[54.05,10.1],[59.75,15.75],[0,15.75]],[[54.05,10.1],[54.05,0],[59.75,0],[59.75,15.75]]]");
		b2DistanceJointDef _loc9_;
		b2PrismaticJointDef _loc10_;
		b2RevoluteJointDef _loc11_;
		_loc10_.Initialize(killStarBody,m_ground,b2Vec2(killStarBody->GetPosition().x + 20 / m_physScale,killStarBody->GetPosition().y + 20 / m_physScale),b2Vec2(1,0));
		m_world->CreateJoint(&_loc10_);
		_loc9_.Initialize(_loc8_,_loc6_,b2Vec2(_loc8_->GetPosition().x + 3 / m_physScale,_loc8_->GetPosition().y + 1 / m_physScale),b2Vec2(_loc6_->GetPosition().x + 4 / m_physScale,_loc6_->GetPosition().y + 4 / m_physScale));
		m_world->CreateJoint(&_loc9_);
		_loc9_.Initialize(_loc8_,_loc7_,b2Vec2(_loc8_->GetPosition().x + 57 / m_physScale,_loc8_->GetPosition().y + 1 / m_physScale),b2Vec2(_loc7_->GetPosition().x + 4 / m_physScale,_loc7_->GetPosition().y + 4 / m_physScale));
		m_world->CreateJoint(&_loc9_);
		_loc9_.Initialize(_loc6_,_loc7_,b2Vec2(_loc6_->GetPosition().x + 4 / m_physScale,_loc6_->GetPosition().y + 4 / m_physScale),b2Vec2(_loc7_->GetPosition().x + 4 / m_physScale,_loc7_->GetPosition().y + 4 / m_physScale));
		m_world->CreateJoint(&_loc9_);
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 500 || myContactListener->has(killStarBody))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(C("killStar")->x() < -1050)
		{
			killStarDirection = 1;
		}
		if(C("killStar")->x() > -824)
		{
			killStarDirection = -1;
		}
		killStarBody->SetLinearVelocity(b2Vec2(4 * killStarDirection,0));
	}
};


// ---- Level_13
class Level_13 : public Level {
public:
	static bool greenCheckLevel;
	int movePlat2BodyDirection = 0;
	b2Body *greenBarierBody = nullptr;
	b2Body *killStar1Body = nullptr;
	b2Body *killStar2Body = nullptr;
	int ballI = 0;
	b2Body *kingStarBody2 = nullptr;
	b2Body *kingStarBody1 = nullptr;
	b2Body *movePlat1Body = nullptr;
	b2Body *movePlat2Body = nullptr;
	b2Body *kingStarBody3 = nullptr;
	int movePlat1BodyDirection = 0;
	Level_13(Library *lib) : Level(lib, "Levels.Level_13", 13) {

		id = 13;
		CreateBody("mainPlat","Polygon",0,defaultFriction,defaultRestitution,"[[[-208.5,-55],[-208.5,-34.05],[-268.45,-34.05],[-268.45,-55]],[[-695.55,11],[-624.5,11],[-695.55,29]],[[-624.5,11],[-268.45,-55],[-268.45,-34.05],[-622.5,29],[-695.55,29]]]");
		kingStarBody1 = CreateBody("kingStar1","Polygon",2 * defaultDensity,defaultFriction,defaultRestitution,"[[[30.65,-67.7],[53,-53],[-18.6,-7.65],[-53.05,-53],[-28.3,-69.35],[-0.05,-75]],[[-75.05,0],[-18.6,-7.65],[-68.9,30.1]],[[-18.6,-7.65],[53,-53],[69.2,-27.7],[74.95,0],[67.9,28.8],[53,53.05],[30.3,67.25],[-0.05,75],[-27.65,68.1],[-53.05,53.05],[-68.9,30.1]]]");
		movePlat1Body = CreateBody("movePlat1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[65,-5],[65,5],[-65,5],[-65,-5]]]");
		movePlat2Body = CreateBody("movePlat2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[65,-5],[65,5],[-65,5],[-65,-5]]]");
		CreateBody("skyLeft","Polygon",0,defaultFriction,defaultRestitution,"[[[0,191.25],[10.25,191.25],[10.25,236.25],[0,245.5]],[[199.75,460],[114.75,444.2],[123.75,435.85],[199.75,451]],[[114.75,444.2],[114.75,245.5],[123.75,345.25],[123.75,435.85]],[[199.75,359],[123.75,345.25],[123.75,336.25],[199.75,350]],[[123.75,345.25],[114.75,245.5],[123.75,336.25]],[[123.75,336.25],[114.75,245.5],[123.75,245.25]],[[114.75,245.5],[0,245.5],[10.25,236.25],[123.75,236.25],[123.75,245.25]],[[199.75,259],[123.75,245.25],[123.75,236.25],[199.75,250]]]");
		CreateBody("skyRight","Polygon",0,defaultFriction,defaultRestitution,"[[[76,132],[85,132],[76,286.85]],[[0,300],[76,286.85],[76,295.85],[0,309]],[[76,286.85],[85,132],[76,295.85]],[[76,295.85],[85,132],[85,394.8],[76,386.85]],[[0,400],[76,386.85],[85,394.8],[0,409]]]");
		greenBarierBody = CreateBody("greenBarier","Polygon",0,defaultFriction,defaultRestitution,"[[[10,-75],[10,75],[-10,75],[-10,-75]]]");
		CreateBody("pereval","Polygon",0,defaultFriction,defaultRestitution,"[[[-56,10],[-56,-10],[56,-10],[56,10]]]");
		CreateBody("pereval2","Polygon",0,defaultFriction,defaultRestitution,"[[[-56,10],[-56,-10],[56,-10],[56,10]]]");
		killStar1Body = CreateBody("killStar1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-15,0.2],[-2.15,-2.05],[-2.05,2.1]],[[-2.15,-2.05],[-0.25,-15],[2,-2.15],[2.1,2],[0.2,15],[-2.05,2.1]],[[15,-0.25],[2.1,2],[2,-2.15]]]");
		killStar2Body = CreateBody("killStar2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-15,0.2],[-2.15,-2.05],[-2.05,2.1]],[[-2.15,-2.05],[-0.25,-15],[2,-2.15],[2.1,2],[0.2,15],[-2.05,2.1]],[[15,-0.25],[2.1,2],[2,-2.15]]]");
		if(greenCheckLevel)
		{
			DestroyBody(greenBarierBody);
		}
		b2DistanceJointDef _loc1_;
		b2PrismaticJointDef _loc2_;
		_loc2_.Initialize(movePlat1Body,m_ground,movePlat1Body->GetWorldCenter(),b2Vec2(1,0));
		_loc2_.enableLimit = false;
		_loc2_.enableMotor = false;
		m_world->CreateJoint(&_loc2_);
		movePlat1BodyDirection = -1;
		_loc2_.Initialize(movePlat2Body,m_ground,movePlat2Body->GetWorldCenter(),b2Vec2(1,0));
		_loc2_.enableLimit = false;
		_loc2_.enableMotor = false;
		m_world->CreateJoint(&_loc2_);
		movePlat2BodyDirection = -1;
		_loc1_.Initialize(killStar1Body,m_ground,killStar1Body->GetPosition(),b2Vec2(killStar1Body->GetPosition().x - 100 / m_physScale,killStar1Body->GetPosition().y - 100 / m_physScale));
		m_world->CreateJoint(&_loc1_);
		_loc1_.Initialize(killStar2Body,m_ground,killStar2Body->GetPosition(),b2Vec2(killStar2Body->GetPosition().x + 100 / m_physScale,killStar2Body->GetPosition().y - 100 / m_physScale));
		m_world->CreateJoint(&_loc1_);
		killStar1Body->SetAngularVelocity(10);
		killStar2Body->SetAngularVelocity(10);
		C("greenCheck")->stop();
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 500 || myContactListener->has(kingStarBody1) || myContactListener->has(killStar1Body) || myContactListener->has(killStar2Body))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(C("movePlat1")->x() < -1237)
		{
			movePlat1BodyDirection = 1;
		}
		if(C("movePlat1")->x() > -863)
		{
			movePlat1BodyDirection = -1;
		}
		movePlat1Body->SetLinearVelocity(b2Vec2(3 * movePlat1BodyDirection,0));
		if(C("movePlat2")->x() < -572)
		{
			movePlat2BodyDirection = 1;
		}
		if(C("movePlat2")->x() > -68)
		{
			movePlat2BodyDirection = -1;
		}
		movePlat2Body->SetLinearVelocity(b2Vec2(3 * movePlat2BodyDirection,0));
		if(playerBox->hitTestObject(C("greenCheck")) && C("greenCheck")->current_frame() == 1)
		{
			C("greenCheck")->goto_and_stop(2);
			greenCheckLevel = true;
			DestroyBody(greenBarierBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			}
		}
	}
};


// ---- Level_14
class Level_14 : public Level {
public:
	b2Body *movePlatform1Body = nullptr;
	bool killRollGo = false;
	b2Body *bluePlatBody = nullptr;
	b2Body *drop1Body = nullptr;
	int movePlatform1BodyDirection = 0;
	b2Body *killRollBallBody = nullptr;
	Level_14(Library *lib) : Level(lib, "Levels.Level_14", 14) {

		b2PrismaticJointDef _loc3_;
		id = 14;
		CreateBody("firstPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[140,10],[-110,10],[-110,-10],[140,-10]]]");
		movePlatform1Body = CreateBody("movePlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-60,-5.35],[-52.1,-17.1],[-52.1,-5],[-60,5]],[[60,5],[-60,5],[-52.1,-5],[60,-5]]]");
		CreateBody("catapultPlat","Polygon",0,defaultFriction,defaultRestitution,"[[[94.8,-44],[247.5,-44],[-16.1,-12.95]],[[-247.5,-12.95],[-16.1,-12.95],[-247.5,44]],[[-16.1,-12.95],[247.5,-44],[247.5,44],[-247.5,44]]]");
		CreateBody("ball40","Circle",2,0.2,defaultRestitution,"[45]");
		b2Body *_loc1_ = CreateBody("catapultOpora","Polygon",0,defaultFriction,defaultRestitution,"[[[-0.25,-4.75],[18.25,24.75],[-18.25,24.75]]]");
		b2Body *_loc2_ = CreateBody("catapult","Polygon",0.5,defaultFriction,defaultRestitution,"[[[-72.05,-16.75],[-71.3,-10.4],[-77.25,-16.75]],[[-71.3,-10.4],[-69.4,-5.75],[-70.25,1],[-74.25,-3.65],[-76.55,-10.1],[-77.25,-16.75]],[[-70.25,1],[-69.4,-5.75],[-65.15,-3],[-65,3]],[[54.4,3],[-65,3],[-46.65,-3],[54.4,-3]],[[-46.65,-3],[-65,3],[-53.8,-3],[-44.1,-7.1]],[[-42.6,-11.9],[-44.1,-7.1],[-47.15,-13.55],[-47.15,-17],[-41.9,-17]],[[-47.15,-13.55],[-44.1,-7.1],[-48.15,-9.7]],[[-48.15,-9.7],[-44.1,-7.1],[-50.25,-5.75]],[[-50.25,-5.75],[-44.1,-7.1],[-53.8,-3]],[[-53.8,-3],[-65,3],[-60,-2.25]],[[-60,-2.25],[-65,3],[-65.15,-3]]]");
		CreateBody("floor","Polygon",0,defaultFriction,defaultRestitution,"[[[-199.9,9],[-199.9,-9],[257.1,-9],[257.1,9]]]");
		bluePlatBody = CreateBody("bluePlat","Polygon",0,defaultFriction,defaultRestitution,"[[[-44.8,-5],[39.05,-5],[47.6,5],[-44.8,5]],[[39.05,-5],[39.05,-17.3],[47.6,-4.9],[47.6,5]]]");
		CreateBody("checkPlat","Polygon",0,defaultFriction,defaultRestitution,"[[[158,-10],[158,10],[-62,10],[-62,-10]]]");
		drop1Body = CreateBody("dropPlat","Polygon",0,defaultFriction,defaultRestitution,"[[[-62,5],[-62,-5],[62,-5],[62,5]]]");
		CreateBody("finishPlat","Polygon",0,defaultFriction,defaultRestitution,"[[[79.9,-10],[162.5,-10],[162.5,83.5],[17.9,27.1]],[[-135.25,27.1],[17.9,27.1],[162.5,83.5],[-118.25,59.5]],[[-250.45,59.5],[-118.25,59.5],[162.5,83.5],[-250.45,79.5]]]");
		killRollBallBody = CreateBody("killRollBall","Circle",defaultDensity,defaultFriction,defaultRestitution,"[50]");
		CreateBody("barier","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[20,0],[20,50],[0,50]]]");
		_loc3_ = b2PrismaticJointDef();
		b2RevoluteJointDef _loc4_;
		_loc3_.Initialize(movePlatform1Body,m_ground,movePlatform1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc3_.enableLimit = false;
		_loc3_.enableMotor = false;
		m_world->CreateJoint(&_loc3_);
		movePlatform1BodyDirection = 1;
		_loc4_.Initialize(_loc2_,_loc1_,_loc2_->GetPosition());
		m_world->CreateJoint(&_loc4_);
		C("blueCheck")->stop();
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 750 || myContactListener->has(killRollBallBody))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(C("movePlatform1")->y() < 232)
		{
			movePlatform1BodyDirection = 1;
		}
		if(C("movePlatform1")->y() > 640)
		{
			movePlatform1BodyDirection = -1;
		}
		movePlatform1Body->SetLinearVelocity(b2Vec2(0,3 * movePlatform1BodyDirection));
		if(playerBox->hitTestObject(C("blueCheck")) && C("blueCheck")->current_frame() == 1)
		{
			C("blueCheck")->goto_and_stop(2);
			DestroyBody(bluePlatBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			}
		}
		if(myContactListener->has(drop1Body))
		{
			m_world->DestroyBody(drop1Body);
			drop1Body = CreateBody("dropPlat","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-62,5],[-62,-5],[62,-5],[62,5]]]");
		}
		if(playerBox->x() > 1410 && !killRollGo)
		{
			killRollGo = true;
			killRollBallBody->ApplyImpulse(b2Vec2(-5,0),killRollBallBody->GetPosition());
		}
	}
};


// ---- Level_15
class Level_15 : public Level {
public:
	bool moneyTween = false;
	int moneyFrame = 0;
	b2Body *movePlatformBody = nullptr;
	b2Body *redGateBody = nullptr;
	b2Body *shopLeftSideBody = nullptr;
	int movePlatformBodyDirection = 0;
	Level_15(Library *lib) : Level(lib, "Levels.Level_15", 15) {

		id = 15;
		m_substeps = 4; // see Level::m_substeps
		CreateBody("rampa2","Polygon",0,defaultFriction,defaultRestitution,"[[[-543.75,-135.5],[-487.75,-116.5],[-147.8,14.5],[-24.8,89.05],[-128.4,77.55],[-659.1,-3.15],[-866.95,-54.4],[-866.95,-170],[-766.65,-170],[-726.65,-167.5],[-630.7,-154.5],[-588.65,-146.5]],[[-1606.85,-54.4],[-866.95,-54.4],[-659.1,-3.15],[-1606.85,-3.15]],[[291.95,40.05],[291.95,89.05],[281.45,45.05]],[[281.45,45.05],[291.95,89.05],[267.95,49.55]],[[267.95,49.55],[291.95,89.05],[252,52.55]],[[291.95,89.05],[-24.8,89.05],[227.5,55.05],[252,52.55]],[[227.5,55.05],[-24.8,89.05],[163.45,57.5]],[[163.45,57.5],[-24.8,89.05],[142.45,57.5]],[[142.45,57.5],[-24.8,89.05],[46.45,51.55]],[[46.45,51.55],[-24.8,89.05],[-13.55,44.55]],[[-13.55,44.55],[-24.8,89.05],[-75.8,33.5],[-41.05,39.65]],[[-75.8,33.5],[-24.8,89.05],[-121.3,22.5]],[[-121.3,22.5],[-24.8,89.05],[-147.8,14.5]]]");
		shopLeftSideBody = CreateBody("shopLeftSide","Polygon",0,defaultFriction,defaultRestitution,"[[[81.95,-91.5],[81.95,-53.5],[-230.7,-53.5],[-263,-91.5]],[[182.95,91.5],[-263,91.5],[-230.7,81.75],[182.95,81.75]],[[-263,91.5],[-263,-91.5],[-230.7,-53.5],[-230.7,81.75]]]");
		CreateBody("shopRightSide","Polygon",0,defaultFriction,defaultRestitution,"[[[105.35,-10.9],[105.35,-48.7],[175.45,-48.7],[153.35,-10.9]],[[-175.5,20.95],[153.35,20.95],[175.45,48.7],[-175.5,48.7]],[[153.35,20.95],[153.35,-10.9],[175.45,-48.7],[175.45,48.7]]]");
		CreateBody("step1","Polygon",0,defaultFriction,defaultRestitution,"[[[14.75,-3.5],[14.75,3.5],[-14.75,3.5],[-14.75,-3.5]]]");
		CreateBody("step2","Polygon",0,defaultFriction,defaultRestitution,"[[[14.75,-3.5],[14.75,3.5],[-14.75,3.5],[-14.75,-3.5]]]");
		CreateBody("step3","Polygon",0,defaultFriction,defaultRestitution,"[[[14.75,-3.5],[14.75,3.5],[-14.75,3.5],[-14.75,-3.5]]]");
		redGateBody = CreateBody("redGate","Polygon",0,defaultFriction,defaultRestitution,"[[[-4,-77.65],[4,-77.65],[4,5.35],[-4,5.35]]]");
		CreateBody("finishPlat","Polygon",0,defaultFriction,defaultRestitution,"[[[-160,-87.5],[-115,-61.5],[-160,0]],[[-115,-61.5],[-99,-56],[-160,0]],[[160,0],[-160,0],[-62,-48],[160,-48]],[[-62,-48],[-160,0],[-80.3,-50.5]],[[-80.3,-50.5],[-160,0],[-99,-56]]]");
		CreateBody("barier","Polygon",0,defaultFriction,defaultRestitution,"[[[0,0],[20,0],[20,50],[0,50]]]");
		movePlatformBody = CreateBody("movePlatform","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[30,-21],[30,-11],[-30,-11],[-30,-21]]]");
		CreateBody("underShop","Polygon",0,defaultFriction,defaultRestitution,"[[[-353.55,42.3],[-353.55,-42.3],[353.6,-42.3],[353.6,42.3]]]");
		if(lastCheckNum == 0)
		{
			CreateBody("luk","Polygon",defaultDensity / 3,defaultFriction / 3,defaultRestitution,"[[[-20,2],[-20,-2],[20,-2],[20,2]]]");
		}
		else
		{
			m_sprite->remove_child(C("luk"));
		}
		b2Body *_loc1_ = CreateBody("skateBoard1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-19.6,-31.95],[-14.9,-31.95],[-16.3,-30],[-19.6,-30]],[[-14.9,-31.95],[-7.05,-3.2],[-11.7,0.3],[-16.3,-30]],[[-7.05,-3.2],[9.9,-3.2],[14.55,0.3],[-11.7,0.3]],[[9.9,-3.2],[15.4,-12],[16.7,-12],[14.55,0.3]]]");
		b2Body *_loc2_ = CreateBody("skateWheel11","Circle",defaultDensity,defaultFriction,defaultRestitution,"[6]");
		b2Body *_loc3_ = CreateBody("skateWheel12","Circle",defaultDensity,defaultFriction,defaultRestitution,"[6]");
		b2PrismaticJointDef _loc4_;
		_loc4_.Initialize(movePlatformBody,m_ground,movePlatformBody->GetWorldCenter(),b2Vec2(0,1));
		m_world->CreateJoint(&_loc4_);
		movePlatformBodyDirection = 1;
		b2RevoluteJointDef _loc5_;
		_loc5_.Initialize(_loc1_,_loc2_,b2Vec2(_loc2_->GetPosition().x + 3 / m_physScale,_loc2_->GetPosition().y + 3 / m_physScale));
		m_world->CreateJoint(&_loc5_);
		_loc5_.Initialize(_loc1_,_loc3_,b2Vec2(_loc3_->GetPosition().x + 3 / m_physScale,_loc3_->GetPosition().y + 3 / m_physScale));
		m_world->CreateJoint(&_loc5_);
		C("redCheck")->stop();
	}
	void Update() override {

		b2RevoluteJointDef _loc2_;
		Level::Update();
		if (moneyTween && moneyFrame < 10) {
			float t = ++moneyFrame / 9.3f; // 0.3 s at 31 frames a second
			if (t > 1) t = 1;
			float e = 1 - powf(1 - t, 5);
			C("money")->set_scale(1 - e, 1 - e);
		}
		if(playerBox->y() > 860 || playerBox->hitTestObject(C("killLine")))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(playerBox->hitTestObject(C("redCheck")) && C("redCheck")->current_frame() == 1)
		{
			C("redCheck")->goto_and_stop(2);
			m_world->DestroyBody(redGateBody);
			// The open gate lies as a bridge over the shaft, its near end ~1 px above the end of the shop floor: a
			// step the cart's 3 px wheels could not climb (the cart stopped and tipped over it). Its corner that
			// meets the wheels is bevelled into a gentle ramp starting below the floor (physics only, the
			// picture is unchanged). The hinge cannot move: the gate swings with 0.35 px to spare.
			redGateBody = CreateBody("redGate","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-4,-77.65],[4,-77.65],[4,5.35],[-2.8,5.35],[-4,0.35]]]");
			_loc2_ = b2RevoluteJointDef();
			_loc2_.Initialize(shopLeftSideBody,redGateBody,redGateBody->GetPosition());
			m_world->CreateJoint(&_loc2_);
			redGateBody->SetAngularVelocity(3);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			}
		}
		if(C("movePlatform")->y() < 211)
		{
			movePlatformBodyDirection = 1;
		}
		if(C("movePlatform")->y() > 368)
		{
			movePlatformBodyDirection = -1;
		}
		movePlatformBody->SetLinearVelocity(b2Vec2(0,3 * movePlatformBodyDirection));
		if(C("killLine")->x() < 73)
		{
			C("killLine")->set_x(387);
		}
		else
		{
			C("killLine")->set_x(C("killLine")->x() - 4);
		}
		if(playerBox->hitTestObject(C("money")))
		{
			// Tweener: scale to 0 in 0.3 s, easeOutQuint
			moneyTween = true;
		}
	}
};


// ---- Level_16
class Level_16 : public Level {
public:
	static bool isStrelka;
	int killRollBall2Direction = -1;
	b2Body *movePlatform1Body = nullptr;
	b2Body *killRollBall1Body = nullptr;
	b2Body *movePlatform2Body = nullptr;
	b2Body *axe1Body = nullptr;
	b2Body *bluePlatformBody = nullptr;
	int movePlatform1BodyDirection = 0;
	b2Body *killRollBall2Body = nullptr;
	b2Body *dropPlatformBody = nullptr;
	b2Body *jumpPlatform1Body = nullptr;
	int movePlatform2BodyDirection = 0;
	b2PrismaticJoint *jumpPlatform1Joint = nullptr;
	int killRollBall1Direction = 1;
	Level_16(Library *lib) : Level(lib, "Levels.Level_16", 16) {

		id = 16;
		C("strelka")->visible = isStrelka;
		CreateBody("firstPlat","Polygon",0,defaultFriction,defaultRestitution,"[[[218.95,252],[-95,252],[218.95,220.05]],[[218.95,220.05],[-95,252],[-69,197.05],[245.95,197.05],[245.95,207.05]],[[-95,252],[-95,-251.95],[-69,124],[-69,197.05]],[[-95,-251.95],[217.95,-251.95],[89,151],[-69,124]],[[89,151],[217.95,-251.95],[217.95,171.95],[89,171.95]]]");
		CreateBody("plat2","Polygon",0,defaultFriction,defaultRestitution,"[[[-131,10],[-131,-10],[131,-10],[131,10]]]");
		CreateBody("plat1","Polygon",0,defaultFriction,defaultRestitution,"[[[-55,-10],[55,-10],[55,10],[-55,10]]]");
		movePlatform1Body = CreateBody("movePlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-40,5],[-40,-5],[40,-5],[40,5]]]");
		movePlatform2Body = CreateBody("movePlatform2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-40,5],[-40,-5],[40,-5],[40,5]]]");
		jumpPlatform1Body = CreateBody("jumpPlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		CreateBody("dangerPlato","Polygon",0,defaultFriction,defaultRestitution,"[[[-210,10],[-210,-10],[210,-10],[210,10]]]");
		bluePlatformBody = CreateBody("bluePlato","Polygon",0,defaultFriction,defaultRestitution,"[[[-210,10],[-210,-10],[210,-10],[210,10]]]");
		dropPlatformBody = CreateBody("dropPlatform","Polygon",0,defaultFriction,defaultRestitution,"[[[-62,-5],[62,-5],[62,5],[-62,5]]]");
		killRollBall1Body = CreateBody("killRollBall1","Circle",defaultDensity,defaultFriction,defaultRestitution,"[50]");
		killRollBall2Body = CreateBody("killRollBall2","Circle",defaultDensity,defaultFriction,defaultRestitution,"[50]");
		CreateBody("finishPlato","Polygon",0,defaultFriction,defaultRestitution,"[[[74.7,-41.95],[316,-41.95],[316,42],[-13.75,22]],[[-316,22],[-13.75,22],[316,42],[-316,42]]]");
		axe1Body = CreateBody("axe1","Polygon",2 * defaultDensity,defaultFriction,defaultRestitution,"[[[25.5,-1.5],[40.5,-1.5],[40.5,113.5],[25.5,113.5]],[[0.5,116.5],[25.5,113.5],[40.5,113.5],[67.5,116.5],[67.5,175.5],[0.5,175.5]]]");
		b2PrismaticJointDef _loc1_;
		_loc1_.Initialize(movePlatform1Body,m_ground,movePlatform1Body->GetWorldCenter(),b2Vec2(1,0));
		_loc1_.enableLimit = false;
		_loc1_.enableMotor = false;
		m_world->CreateJoint(&_loc1_);
		movePlatform1BodyDirection = 1;
		_loc1_.Initialize(movePlatform2Body,m_ground,movePlatform2Body->GetWorldCenter(),b2Vec2(1,0));
		_loc1_.enableLimit = false;
		_loc1_.enableMotor = false;
		m_world->CreateJoint(&_loc1_);
		movePlatform2BodyDirection = 1;
		_loc1_.Initialize(jumpPlatform1Body,m_ground,jumpPlatform1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc1_.lowerTranslation = 0;
		_loc1_.upperTranslation = 1;
		_loc1_.enableLimit = true;
		_loc1_.maxMotorForce = 0;
		_loc1_.motorSpeed = 200;
		_loc1_.enableMotor = true;
		jumpPlatform1Joint = (b2PrismaticJoint *)m_world->CreateJoint(&_loc1_);
		b2RevoluteJointDef _loc2_;
		_loc2_.Initialize(axe1Body,m_ground,b2Vec2(2767 / m_physScale,-60 / m_physScale));
		m_world->CreateJoint(&_loc2_);
		C("blueCheck1")->stop();
		C("blueCheck2")->stop();
		C("blueCheck3")->stop();
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 1000 || myContactListener->has(killRollBall1Body) || myContactListener->has(killRollBall2Body) || myContactListener->has(axe1Body))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(playerBox->hitTestObject(C("wrongWay")))
		{
			lastCheckNum = 0;
			isStrelka = true;
		}
		if(C("movePlatform1")->x() < 457)
		{
			movePlatform1BodyDirection = 1;
		}
		if(C("movePlatform1")->x() > 787)
		{
			movePlatform1BodyDirection = -1;
		}
		movePlatform1Body->SetLinearVelocity(b2Vec2(3 * movePlatform1BodyDirection,0));
		if(C("movePlatform2")->x() < 999)
		{
			movePlatform2BodyDirection = 1;
		}
		if(C("movePlatform2")->x() > 1350)
		{
			movePlatform2BodyDirection = -1;
		}
		movePlatform2Body->SetLinearVelocity(b2Vec2(3 * movePlatform2BodyDirection,0));
		if(myContactListener->has(jumpPlatform1Body))
		{
			jumpPlatform1Joint->SetMaxMotorForce(250);
			if(soundIs && !jumpPlatformSoundChannel)
			{
			   jumpPlatformSoundChannel.play(snd.jumpPlatform);
			}
		}
		else
		{
			jumpPlatform1Joint->SetMaxMotorForce(0);
		}
		if(playerBox->hitTestObject(C("blueCheck1")) && C("blueCheck1")->current_frame() == 1)
		{
			C("blueCheck1")->goto_and_stop(2);
			DestroyBody(bluePlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
		if(playerBox->hitTestObject(C("blueCheck2")) && C("blueCheck2")->current_frame() == 1)
		{
			C("blueCheck2")->goto_and_stop(2);
			DestroyBody(bluePlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
		if(playerBox->hitTestObject(C("blueCheck3")) && C("blueCheck3")->current_frame() == 1)
		{
			C("blueCheck3")->goto_and_stop(2);
			DestroyBody(bluePlatformBody);
			if(soundIs && !checkBoxSoundChannel)
			{
			   checkBoxSoundChannel.play(snd.checkBox);
			   checkBoxSoundChannel.volume(transformCheckBoxSound);
			}
		}
		if(myContactListener->has(dropPlatformBody))
		{
			m_world->DestroyBody(dropPlatformBody);
			dropPlatformBody = CreateBody("dropPlatform","Polygon",3 * defaultDensity,defaultFriction,defaultRestitution,"[[[-62,-5],[62,-5],[62,5],[-62,5]]]");
		}
		if(C("killRollBall1")->x() < 1450)
		{
			killRollBall1Direction = 1;
		}
		if(C("killRollBall1")->x() > 1750)
		{
			killRollBall1Direction = -1;
		}
		killRollBall1Body->SetAngularVelocity(5 * killRollBall1Direction);
		if(C("killRollBall2")->x() < 2120)
		{
			killRollBall2Direction = 1;
		}
		if(C("killRollBall2")->x() > 2495)
		{
			killRollBall2Direction = -1;
		}
		killRollBall2Body->SetAngularVelocity(5 * killRollBall2Direction);
	}
};


// ---- Level_17
class Level_17 : public Level {
public:
	b2Body *starBody = nullptr;
	b2Body *movePlatform1Body = nullptr;
	b2Body *movePlatform2Body = nullptr;
	b2Body *killStarPartBody = nullptr;
	int movePlatform1BodyDirection = 0;
	int movePlatform2BodyDirection = 0;
	b2PrismaticJoint *jumpPlatform1Joint = nullptr;
	b2Body *jumpPlatform1Body = nullptr;
	Level_17(Library *lib) : Level(lib, "Levels.Level_17", 17) {

		b2PrismaticJointDef _loc2_;
		b2RevoluteJointDef _loc3_;
		id = 17;
		b2Body *_loc1_ = CreateBody("kingCrown1","Polygon",0,defaultFriction,defaultRestitution,"[[[686.25,10.5],[706.05,-27.4],[717.65,5.45]],[[508.8,-8.85],[505.8,112.95],[455.85,100.95],[500.65,-10.1]],[[505.8,112.95],[509.8,180.9],[429.85,146.9],[455.85,100.95]],[[509.8,180.9],[533.8,212.9],[387.85,186.9],[429.85,146.9]],[[387.85,186.9],[533.8,212.9],[-58,224.9],[-33.3,205.4],[113.95,190.9],[143.95,188.9],[343.85,186.9]],[[273.5,-120.6],[248.6,-134.35],[217,-197.85],[253.95,-198.4],[266.4,-162.65]],[[296.45,-192.45],[266.4,-162.65],[253.95,-198.4]],[[248.6,-134.35],[271.9,78.95],[222.25,-133.95],[217,-197.85]],[[175.1,-192.05],[217,-197.85],[205.15,-162.9]],[[205.15,-162.9],[217,-197.85],[222.25,-133.95],[197.8,-120.65]],[[222.25,-133.95],[271.9,78.95],[203.9,86.95]],[[271.9,78.95],[287.9,128.95],[203.9,86.95]],[[287.9,128.95],[309.9,166.9],[171.95,158.9],[203.9,86.95]],[[309.9,166.9],[343.85,186.9],[143.95,188.9],[171.95,158.9]],[[18.3,39.4],[-10.15,29.25],[5.75,-1.4]],[[-10.15,29.25],[-10.3,29.3],[-47.9,-29.8],[-34.85,-69.95],[-11.3,-35.2],[5.75,-1.4]],[[31.65,-34.9],[5.75,-1.4],[-11.3,-35.2]],[[-10.3,29.3],[34,120.95],[-33.3,32.95],[-47.9,-29.8]],[[-88.65,-18.6],[-47.9,-29.8],[-55.05,6.4]],[[-55.05,6.4],[-47.9,-29.8],[-33.35,32.9],[-56.75,49.3]],[[-33.35,32.9],[-47.9,-29.8],[-33.3,32.95]],[[-33.3,32.95],[34,120.95],[-33.3,205.4]],[[34,120.95],[81.95,176.9],[-33.3,205.4]],[[81.95,176.9],[113.95,190.9],[-33.3,205.4]],[[533.8,212.9],[571.8,212.9],[629.75,402.85],[-135.95,402.85],[-58,224.9]],[[-205.45,10.5],[-237.6,5.3],[-225.25,-27.4]],[[-237.6,5.3],[-238.15,5.7],[-283.2,-45.5],[-277.7,-87.35],[-248.2,-57.5],[-225.25,-27.4]],[[-205.9,-65.05],[-225.25,-27.4],[-248.2,-57.5]],[[-238.15,5.7],[-108.55,188.9],[-257.95,14.15],[-283.2,-45.5]],[[-321.25,-27],[-283.2,-45.5],[-283.65,-8.6]],[[-283.65,-8.6],[-283.2,-45.5],[-258,14.1],[-277.45,33.95]],[[-258,14.1],[-283.2,-45.5],[-257.95,14.15]],[[-257.95,14.15],[-108.55,188.9],[-135.95,402.85]],[[-108.55,188.9],[-83.95,216.9],[-135.95,402.85]],[[-83.95,216.9],[-58,224.9],[-135.95,402.85]],[[571.8,212.9],[627.75,150.9],[629.75,402.85]],[[627.75,150.9],[717.65,5.45],[736.95,13.45],[629.75,402.85]],[[717.65,5.45],[706.05,-27.4],[736.95,13.45]],[[706.05,-27.4],[686.7,-65.05],[764.45,-8.6],[758.25,33.95],[736.95,13.45]],[[764.45,-8.6],[686.7,-65.05],[729,-57.5],[764,-45.5],[801.2,-27.4],[801.05,-26.55]],[[758.5,-87.35],[764,-45.5],[729,-57.5]]]");
		CreateBody("kingCrown2","Polygon",0,defaultFriction,defaultRestitution,"[[[686.25,10.5],[706.05,-27.4],[717.65,5.45]],[[516.8,68.9],[505.8,112.95],[468.85,119.45]],[[505.8,112.95],[509.8,180.9],[448.35,138.9],[468.85,119.45]],[[509.8,180.9],[533.8,212.9],[386.35,173.9],[448.35,138.9]],[[386.35,173.9],[533.8,212.9],[373,176.4]],[[373,176.4],[533.8,212.9],[352.35,176.4]],[[352.35,176.4],[533.8,212.9],[143.95,188.9],[171.95,158.9],[337.1,174.2]],[[273.5,-120.6],[248.6,-134.35],[235.5,-238.15],[253.95,-198.4],[266.4,-162.65]],[[296.45,-192.45],[266.4,-162.65],[253.95,-198.4]],[[248.6,-134.35],[273.4,78.95],[222.25,-133.95],[217,-197.85],[235.5,-238.15]],[[175.1,-192.05],[217,-197.85],[205.15,-162.9]],[[205.15,-162.9],[217,-197.85],[222.25,-133.95],[197.8,-120.65]],[[222.25,-133.95],[273.4,78.95],[203.9,86.95]],[[273.4,78.95],[290.9,127.95],[203.9,86.95]],[[290.9,127.95],[305.1,152.05],[203.9,86.95]],[[305.1,152.05],[321.9,167.4],[171.95,158.9],[203.9,86.95]],[[321.9,167.4],[337.1,174.2],[171.95,158.9]],[[143.95,188.9],[533.8,212.9],[-58,224.9],[-33.3,205.4],[113.95,190.9]],[[18.3,39.4],[-10.15,29.25],[5.75,-1.4]],[[-10.15,29.25],[-10.3,29.3],[-47.9,-29.8],[-34.85,-69.95],[-11.3,-35.2],[5.75,-1.4]],[[31.65,-34.9],[5.75,-1.4],[-11.3,-35.2]],[[-10.3,29.3],[34,120.95],[-33.3,32.95],[-47.9,-29.8]],[[-88.65,-18.6],[-47.9,-29.8],[-55.05,6.4]],[[-55.05,6.4],[-47.9,-29.8],[-33.35,32.9],[-56.75,49.3]],[[-33.35,32.9],[-47.9,-29.8],[-33.3,32.95]],[[-33.3,32.95],[34,120.95],[-33.3,205.4]],[[34,120.95],[81.95,176.9],[-33.3,205.4]],[[81.95,176.9],[113.95,190.9],[-33.3,205.4]],[[533.8,212.9],[571.8,212.9],[629.75,402.85],[-135.95,402.85],[-58,224.9]],[[-205.45,10.5],[-237.6,5.3],[-225.25,-27.4]],[[-237.6,5.3],[-238.15,5.7],[-283.2,-45.5],[-277.7,-87.35],[-248.2,-57.5],[-225.25,-27.4]],[[-205.9,-65.05],[-225.25,-27.4],[-248.2,-57.5]],[[-238.15,5.7],[-108.55,188.9],[-257.95,14.15],[-283.2,-45.5]],[[-321.25,-27],[-283.2,-45.5],[-283.65,-8.6]],[[-283.65,-8.6],[-283.2,-45.5],[-258,14.1],[-277.45,33.95]],[[-258,14.1],[-283.2,-45.5],[-257.95,14.15]],[[-257.95,14.15],[-108.55,188.9],[-135.95,402.85]],[[-108.55,188.9],[-83.95,216.9],[-135.95,402.85]],[[-83.95,216.9],[-58,224.9],[-135.95,402.85]],[[571.8,212.9],[627.75,150.9],[629.75,402.85]],[[627.75,150.9],[717.65,5.45],[736.95,13.45],[629.75,402.85]],[[717.65,5.45],[706.05,-27.4],[736.95,13.45]],[[706.05,-27.4],[686.7,-65.05],[764.45,-8.6],[758.25,33.95],[736.95,13.45]],[[764.45,-8.6],[686.7,-65.05],[729,-57.5],[764,-45.5],[801.2,-27.4],[801.05,-26.55]],[[758.5,-87.35],[764,-45.5],[729,-57.5]]]");
		jumpPlatform1Body = CreateBody("jumpPlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[100,0],[100,20],[0,20],[0,0]]]");
		killStarPartBody = CreateBody("killStarPart","Polygon",0,defaultFriction,defaultRestitution,"[[[-0.3,-19],[18.5,18.5],[-18.45,19.05]]]");
		starBody = CreateBody("star","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[6.35,-59.65],[19.4,-19.5],[-17.2,-24.9]],[[-17.2,-24.9],[19.4,-19.5],[-34.25,8.9],[-60.15,-24.6]],[[-34.25,8.9],[19.4,-19.5],[-4.55,34.9],[-46.8,49.7]],[[-4.55,34.9],[19.4,-19.5],[26.55,16.7],[28.25,59.6],[4.3,42.2]],[[60.15,-8.3],[26.55,16.7],[19.4,-19.5]]]");
		movePlatform1Body = CreateBody("movePlatform1","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-40,5],[-40,-5],[40,-5],[40,5]]]");
		movePlatform2Body = CreateBody("movePlatform2","Polygon",defaultDensity,defaultFriction,defaultRestitution,"[[[-40,5],[-40,-5],[40,-5],[40,5]]]");
		_loc2_ = b2PrismaticJointDef();
		_loc3_ = b2RevoluteJointDef();
		_loc2_.Initialize(jumpPlatform1Body,m_ground,jumpPlatform1Body->GetWorldCenter(),b2Vec2(0,1));
		_loc2_.lowerTranslation = 0;
		_loc2_.upperTranslation = 1;
		_loc2_.enableLimit = true;
		_loc2_.maxMotorForce = 0;
		_loc2_.motorSpeed = 200;
		_loc2_.enableMotor = true;
		jumpPlatform1Joint = (b2PrismaticJoint *)m_world->CreateJoint(&_loc2_);
		_loc2_.Initialize(movePlatform1Body,m_ground,movePlatform1Body->GetWorldCenter(),b2Vec2(1,0));
		_loc2_.enableLimit = false;
		_loc2_.enableMotor = false;
		m_world->CreateJoint(&_loc2_);
		movePlatform1BodyDirection = 1;
		_loc2_.Initialize(movePlatform2Body,m_ground,movePlatform2Body->GetWorldCenter(),b2Vec2(0,1));
		_loc2_.enableLimit = false;
		_loc2_.enableMotor = false;
		m_world->CreateJoint(&_loc2_);
		movePlatform1BodyDirection = -1;
		_loc3_.Initialize(starBody,_loc1_,starBody->GetPosition());
		m_world->CreateJoint(&_loc3_);
	}
	void Update() override {

		Level::Update();
		if(playerBox->y() > 960 || myContactListener->has(killStarPartBody))
		{
			if(playerBox->IsLive())
			{
			   PlayerDie();
			}
		}
		if(myContactListener->has(jumpPlatform1Body))
		{
			jumpPlatform1Joint->SetMaxMotorForce(150);
			if(soundIs && !jumpPlatformSoundChannel)
			{
			   jumpPlatformSoundChannel.play(snd.jumpPlatform);
			}
		}
		else
		{
			jumpPlatform1Joint->SetMaxMotorForce(0);
		}
		starBody->SetAngularVelocity(-1);
		if(C("movePlatform1")->x() < 903)
		{
			movePlatform1BodyDirection = 1;
		}
		if(C("movePlatform1")->x() > 1123)
		{
			movePlatform1BodyDirection = -1;
		}
		movePlatform1Body->SetLinearVelocity(b2Vec2(3 * movePlatform1BodyDirection,0));
		if(C("movePlatform2")->y() < 272)
		{
			movePlatform2BodyDirection = 1;
		}
		if(C("movePlatform2")->y() > 430)
		{
			movePlatform2BodyDirection = -1;
		}
		movePlatform2Body->SetLinearVelocity(b2Vec2(0,3 * movePlatform2BodyDirection));
	}
};


bool Level_7::redCheckLevel = false;
bool Level_13::greenCheckLevel = false;
bool Level_16::isStrelka = false;

Level *CreateLevel(Library *lib, int id) {
	switch (id) {
	case 1: return new Level_1(lib);
	case 2: return new Level_2(lib);
	case 3: return new Level_3(lib);
	case 4: return new Level_4(lib);
	case 5: return new Level_5(lib);
	case 6: return new Level_6(lib);
	case 7: return new Level_7(lib);
	case 8: return new Level_8(lib);
	case 9: return new Level_9(lib);
	case 10: return new Level_10(lib);
	case 11: return new Level_11(lib);
	case 12: return new Level_12(lib);
	case 13: return new Level_13(lib);
	case 14: return new Level_14(lib);
	case 15: return new Level_15(lib);
	case 16: return new Level_16(lib);
	case 17: return new Level_17(lib);
	}
	return nullptr;
}

void ResetLevelStatics() {
	Level_7::redCheckLevel = false;
	Level_13::greenCheckLevel = false;
	Level_16::isStrelka = false;
}

} // namespace rb1

// Red Ball 4 Volume 2 (Flash): the 15 levels (Levels/Level_01..15.as), ported from the game's ActionScript 3.
// The shapes are the original's array literals, read by Level::CreateBody. The fields and the level's own functions
// keep the SWF's obfuscated names (f_ and the name), the clips their instance names.
#include "level.h"
#include "../engine/platform.h"
#include <cmath>
#include <string>

namespace rb4f {

static const float PI = 3.14159265358979f;

namespace { // (apart from Volume 1's Level_01..15)

// ---- Level_01
struct Level_01 : Level {
	Level_01(Library *l) : Level(l, 1) {
		Init();

		SetViewPoint(frame.x0,0.4,283);
		SetViewPoint(560,0.4,283);
		SetViewPoint(880,0.3,283);
		SetViewPoint(frame.x1,0.3,283);
		b2Body *_loc1_ = Land(C("land1"), "[[3519.35,121],[1.1,121],[1.1,0],[3519.35,0]]");
		Wood(C("wood1"), Shape::EDGES, "[[101.3,9.05],[110.65,336],[20.4,336],[10.5,9.05]]");
		Wood(C("wood2"), Shape::POLYGON, "[[[72.3,-429.7],[74.85,-314.7],[-37,-314.7],[-42.55,-429.7]],[[76.65,-234.25],[78.75,-139.2],[-33.15,-234.25]],[[78.75,-139.2],[84.1,-68.2],[-33.15,-234.25]],[[84.1,-68.2],[85.8,-53.15],[-29.05,-144.45],[-33.15,-234.25]],[[-29.05,-144.45],[85.8,-53.15],[-31.75,-83.2]],[[-31.75,-83.2],[85.8,-53.15],[-34.25,-59.75]],[[-34.25,-59.75],[85.8,-53.15],[94.7,0],[-50.25,0]]]");
		Wood(C("wood3"), Shape::POLYGON, "[[[51.65,-420.45],[46.65,-242.5],[-38.2,-244.5],[-33.3,-420.45]],[[45.05,-159.5],[45.05,-48.45],[-42.2,-63.95],[-40.3,-159.5]],[[-42.2,-63.95],[45.05,-48.45],[49.15,0],[-51.65,0]]]");
		Wood(C("stumb1"), Shape::EDGES, "[[58.05,-130.15],[82.3,-71.55],[-72.7,-71.55],[-58.75,-118.65],[-53.2,-156.45],[-53.55,-156.45],[-53.2,-156.45],[-53.1,-156.95],[-53.2,-156.45],[50.05,-156.45]]");
		Wood(C("stumb2"), Shape::EDGES, "[[59.8,-68.2],[-52.15,-69.7],[-41.05,-121.2],[-40.6,-243.55],[37.15,-241.85],[46.2,-152.4]]");
		CreateLedge(C("wood2"), "[[-94.75,-83.2],[-31.75,-83.2]]");
		CreateLedge(C("wood2"), "[[-75.65,-159.45],[-29.75,-159.45]]");
		CreateLedge(C("wood3"), "[[45.05,-159.5],[134.4,-159.5]]");
		CreateLedge(C("wood3"), "[[45.05,-82.75],[91.75,-82.75]]");
		CreateSpriteBody(C("beam1"), b2_dynamicBody, {1,0.8,0}, false, Shape::CIRCLE, "[85]");
		CreateRollBox(C("roll1"), 360, 800, 1);
	}
};

// ---- Level_02
struct Level_02 : Level {
	Button * f_sq = nullptr; // §+%§
	Level_02(Library *l) : Level(l, 2) {
		Init();

		SetViewPoint(frame.x0,0.3,-54);
		SetViewPoint(C("wood1")->x(),0.3,-54);
		SetViewPoint(-240,0.6,-54);
		SetViewPoint(-50,0.35,-54);
		SetViewPoint(frame.x1,0.35,-54);
		Checkpoint(Point(-170,-150));
		Checkpoint(Point(954,80));
		Land(C("land1"), "[[1728.25,100],[-0.05,100],[-0.05,2],[1676.2,2.55],[1737.15,2]]");
		Land(C("land2"), "[[1728.25,100],[-0.05,100],[-0.05,2],[1676.2,2.55],[1737.15,2]]");
		Wood(C("wood1"), Shape::EDGES, "[[119.85,57.45],[44,57.45],[45.45,124.9],[-42.3,124.9],[-53.15,-248.5],[37.35,-248.5],[43.7,43.2],[119.85,43.2]]");
		Wood(C("wood2"), Shape::POLYGON, "[[[47.5,-204.95],[45.3,-111.25],[-51.2,-118.95],[-49.7,-204.95]],[[43,-18],[47.95,121],[-47.05,204.95],[-54.05,43.5],[-53,-18]],[[47.95,121],[48.45,121],[54.05,204.95],[-47.05,204.95]],[[101.8,-33],[101.8,-18],[-132.8,-18],[-132.8,-33]]]");
		Wood(C("wood3"), Shape::EDGES, "[[38.3,123.65],[-51.55,123.65],[-50.35,56.25],[-124.25,56.25],[-124.25,42.75],[-50.1,42.75],[-44.9,-248.2],[45.45,-247.8]]");
		Wood(C("wood4"), Shape::POLYGON, "[[[88.25,-1.15],[83.5,252.5],[2.3,171.05],[-3.35,-1.15]],[[-1.35,252.5],[2.3,171.05],[83.5,252.5]],[[81.95,326.95],[88.15,416],[-15.2,416],[-4.75,326.95]]]");
		CreateLedge(C("wood2"), "[[-133.55,121],[-50.7,121]]");
		CreateLedge(C("wood4"), "[[83.9,233],[143.55,233]]");
		CreateLedge(C("wood4"), "[[84.5,172.2],[164.5,172.2]]");
		CreateRollBox(C("roll1"), C("wood4")->x(), C("stumb1")->x(), 1);
		CreateRollBox(C("roll2"), C("wood4")->x(), C("stumb1")->x(), -1);
		CreateSaw(C("blade1"), -50, 530, -1);
		Wood(C("stumb1"), Shape::EDGES, "[[64.45,-62.35],[86.4,-5.7],[-71.15,-5.7],[-55.2,-51],[-49.7,-90],[58.25,-90]]");
		CreateWater(C("water1"));
	}
};

// ---- Level_03
struct Level_03 : Level {
	float f_lbL = 0; // Number
	Level_03(Library *l) : Level(l, 3) {
		Init();

		SetViewPoint(frame.x0,0.4,-230);
		SetViewPoint(-680,0.4,-230);
		SetViewPoint(-440,0.3,-230);
		SetViewPoint(50,0.3,-230);
		SetViewPoint(515,0.4,-230);
		SetViewPoint(frame.x1,0.4,-230);
		Checkpoint(Point(-405,-318));
		Checkpoint(Point(1043,-93));
		Land(C("land1"), "[[1882.6,94],[0,94],[0,0],[1893.6,0]]");
		Land(C("land2"), "[[1733.95,0],[10,0],[0,-97],[1733.95,-97]]");
		Wood(C("stumb1"), Shape::EDGES, "[[59.85,-39],[68.65,0],[-68.65,0],[-63.15,-26],[-54.15,-82],[51.35,-82]]");
		Wood(C("stumb2"), Shape::EDGES, "[[20.05,-80.75],[-99.55,-80.75],[-95.25,-125],[-94.25,-156],[13.2,-156]]");
		Wood(C("wood1"), Shape::EDGES, "[[223.9,-210.15],[250.05,-195.15],[301,-156.75],[347.6,-118.25],[375.05,-99],[398.6,-86.45],[424.1,-74.4],[452.8,-64.3],[484,-55.8],[491.8,-54.2],[513.4,-52.5],[524.65,-53],[546.9,-56.75],[559.95,-60.8],[578.3,-70.65],[590.1,-78.55],[598.65,-66.95],[585.65,-57.95],[558.15,-44.45],[525.65,-37.95],[485.15,-39.95],[449.65,-49.95],[409.15,-64.95],[369.65,-85.95],[341.15,-105.45],[243.65,-181.95],[222.15,-194.45],[196.15,-204.95],[159.65,-213.95],[131.7,-217.45],[79.3,-220],[79.2,-220],[95.25,0],[-36.75,0],[-22.75,-210.95],[-22.75,-220],[-95.25,-220],[-95.25,-235],[78.2,-235],[132,-232.55],[158.5,-228.95],[199.05,-219.65]]");
		Wood(C("wood1front"), Shape::EDGES, "[[53.4,-104.95],[53.4,0],[-45.55,0],[-53.45,-104.95]]");
		CreateLedge(C("stumb2"), "[[13.2,-156],[80.95,-156]]");
		Wood(C("stumb3"), Shape::EDGES, "[[55.8,-38.65],[63.8,0],[-63.8,0],[-59.35,-84],[53.15,-84]]");
		CreateRollBox(C("roll1"), -1233, -570, -1);
		CreateRollBox(C("roll2"), -1233, -570, 1);
		CreateRollBox(C("roll3"), 0, 0, 0);
		Wood(C("wood2"), Shape::EDGES, "[[49,-85.55],[-40.4,-85.55],[-36.5,-133.55],[-36.5,-176.55],[-46.05,-432],[40.2,-432],[49,-190.55]]");
		CreateLedge(C("wood2"), "[[49,-168.4],[134.3,-168.4]]");
		CreateLedge(C("wood2"), "[[49,-93.55],[115.8,-93.55]]");
		CreateSpriteBody(C("beam1"), b2_dynamicBody, {1,0.8,0.2}, false, Shape::CIRCLE, "[85]");
		CreateSaw(C("blade1"), 1030, 1516, -1);
		Wood(C("wood3"), Shape::POLYGON, "[[[47.25,-416.45],[47.25,-235.5],[-44.75,-235.5],[-38.75,-416.45]],[[47.25,-160.5],[47.25,-124.5],[-53.75,0],[-47.75,-160.5]],[[53.75,0],[-53.75,0],[47.25,-124.5]]]");
		CreateDoor(C("door1"), CreateSwitch(C("button1"), -1));
		CreateWater(C("water1"));
	}
	void Update() override {
		Level::Update();
		if(C("beam1")->current_frame() > 1)
		{
			if(f_lbL < 1)
			{
				f_lbL += DT;
			}
			else if(player->sprite->x() < 1400 || player->sprite->x() < 1600 && player->sprite->y() > -220)
			{
				NeedReset();
			}
		}
		if(player->sprite->x() > 200)
		{
			Achievement(this, 2);
		}
	}
};

// ---- Level_04
struct Level_04 : Level {
	Slider * f_hide1Obj = nullptr; // §21§
	Slider * f_hide2Obj = nullptr; // §21§
	b2Body * f_bridge1Body = nullptr; // b2Body
	b2Body * f_bridge2Body = nullptr; // b2Body
	Level_04(Library *l) : Level(l, 4) {
		Init();

		SetViewPoint(frame.x0,0.3,-230);
		SetViewPoint(-350,0.3,-230);
		SetViewPoint(175,0.7,-230);
		SetViewPoint(350,0.3,-230);
		SetViewPoint(1150,0.7,-230);
		SetViewPoint(1390,0.5,-230);
		SetViewPoint(frame.x1,0.5,-230);
		Checkpoint(Point(-1240,-318));
		Checkpoint(Point(-340,-318));
		Land(C("land1"), "[[559.25,96],[-259,96],[-259,0],[573.25,0],[563.25,52]]");
		Land(C("land2"), "[[1380.55,96],[-1371,96],[-1380.55,0],[1380.55,0]]");
		b2Body *_loc1_ = Wood(C("wood1"), Shape::POLYGON, "[[[46.9,-412.95],[46.9,-311],[-39.15,-311],[-35.1,-412.95]],[[46.9,-237],[46.9,-173],[-56.9,0],[-42.1,-237]],[[56.9,0],[-56.9,0],[46.9,-173]],[[46.9,-222],[46.9,-237],[104.95,-237],[104.95,-222]]]");
		f_hide1Obj = CreateSlider(C("hide1"), -1, 1, nullptr, 1.4);
		f_hide2Obj = CreateSlider(C("hide2"), -1, 0, nullptr, 1.4);
		b2Body *_loc2_ = CreateSpriteBody(C("gapPlat1"), b2_dynamicBody, {1,0.4,0}, false, Shape::POLYGON, "[[[50,0],[50,15],[-50,15],[-50,0]]]");
		b2Body *_loc3_ = CreateSpriteBody(C("gapPlat2"), b2_dynamicBody, {1,0.4,0}, false, Shape::POLYGON, "[[[50,0],[50,15],[-50,15],[-50,0]]]");
		b2Body *_loc4_ = Wood(C("wood2"), Shape::POLYGON, "[[[69.95,0],[74.95,-196.5],[160.8,0]],[[74.95,-196.5],[74.05,-221.05],[163.95,-221.05],[166.3,-155],[160.8,0]],[[0,-221.05],[0,-236.05],[350.95,-236.05],[350.95,-221.05]],[[66.45,-415.5],[156.95,-415.5],[160.75,-310.05],[70.55,-310.05]]]");
		Rope(Point(-1158,-291), Point(-990,-291), _loc1_, _loc2_, 2, 1);
		Rope(Point(-898,-291), Point(-728,-291), _loc2_, _loc3_, 2, 1);
		Rope(Point(-636,-291), Point(-468,-291), _loc3_, _loc4_, 2, 1);
		CreateWater(C("water1"));
		Wood(C("wood3"), Shape::EDGES, "[[91.5,-414.45],[96.35,-207.5],[202.4,-207.5],[202.4,-192.5],[96.7,-192.5],[99.25,-84.5],[5.1,-84.5],[11.15,-158.5],[-131.25,-158.5],[-131.25,-173.5],[11.85,-173.5],[12.4,-184.5],[18.25,-414.45]]");
		CreateSpriteBody(C("wood4"), b2_staticBody, {0,0.4,0}, false, Shape::EDGES, "[[-150,-273.55],[150,-273.55]]");
		CreateSpriteBody(C("wood4"), b2_staticBody, {0,0.4,0}, false, Shape::EDGES, "[[-150,-142.05],[150,-142.05]]");
		Wood(C("wood5"), Shape::EDGES, "[[55.9,-101.5],[-45.4,-101.5],[-40.5,-202.95],[-44.7,-337.95],[-44.75,-337.95],[-47.5,-426.7],[39.15,-426.7],[52,-210.95]]");
		CreateLedge(C("wood5"), "[[-140.7,-101.5],[-45.4,-101.5]]");
		CreateNinja(C("ninja1"), -275, 110, -1);
		CreateRollBox(C("roll0"), -1975, -1340, -1);
		CreateRollBox(C("roll1"), 592, 838, 1);
		CreateRollBox(C("roll2"), 592, 838, -1);
		CreateDoor(C("door1"), CreateSwitch(C("button1"), -1));
	}
};

// ---- Level_05
struct Level_05 : Level {
	Level_05(Library *l) : Level(l, 5) {
		Init();

		SetViewPoint(frame.x0,0.3,-230);
		SetViewPoint(C("wood1")->x(),0.3,-230);
		SetViewPoint(-916,0.6,-230);
		SetViewPoint(-590,0.4,-230);
		SetViewPoint(200,0.5,-230);
		SetViewPoint(425,0.3,-230);
		SetViewPoint(frame.x1,0.3,-230);
		Checkpoint(Point(-812,-320));
		Checkpoint(Point(475,-242));
		Land(C("land1"), "[[3681.4,92],[0,92],[0,0],[3681.4,0]]");
		Wood(C("wood1"), Shape::EDGES, "[[51.75,-86],[-51.15,-86],[-45.55,-255.45],[-38.05,-414.45],[53.45,-414.45],[47.45,-249.95]]");
		Wood(C("wood2"), Shape::EDGES, "[[42.1,-310.05],[-45.3,-310.05],[-51.5,-415],[38.9,-415]]");
		Wood(C("wood2"), Shape::EDGES, "[[119.05,-222.05],[44.75,-222.05],[51.5,0],[-48.55,0],[-39.5,-212.05],[-40.95,-237.05],[119.05,-237.05]]");
		CreateSlider(C("hide1"), -1, 1, nullptr, 0.5);
		CreateSlider(C("hide2"), 1, 0, nullptr, 0.5);
		CreateSlider(C("hide3"), -1, 1, nullptr, 0.5);
		CreateRollBox(C("roll1"), 0, 0, 0);
		CreateRollBox(C("roll2"), 1070, 1500);
		CreateSpriteBody(C("beam1"), b2_dynamicBody, {1.2,0.8,0}, false, Shape::CIRCLE, "[85]");
		Wood(C("stumb1"), Shape::EDGES, "[[-258.25,-24.65],[-208.65,-45.65],[-156.55,-79.4],[-96.4,-133.1],[-10.4,-133.1],[0,-7.8],[-109.55,-7.8],[-98.55,-112.65],[-148.4,-68.35],[-148.5,-68.3],[-201.8,-33.5],[-201.85,-33.5],[-253.85,-11.45],[-294.05,-2.1],[-331.75,0],[-331.75,-13.4],[-296.85,-15.75]]");
		CreateLedge(C("stumb1"), "[[-6.8,-89.7],[56.95,-89.7]]");
		Wood(C("wood3"), Shape::POLYGON, "[[[30.2,-409.95],[38.4,-233.5],[-52.5,-287.95],[-63,-409.95]],[[-50.8,-233.5],[-52.5,-287.95],[38.4,-233.5]],[[44.05,-156.5],[59,0],[-43.5,0],[-48.4,-156.5]]]");
		CreateLedge(C("wood3"), "[[51.1,-82.5],[111.5,-82.5]]");
		CreateNinja(C("ninja1"), -15, 390, 1);
		CreateSlider(C("hide4"), 1, 0, CreateSwitch(C("button1"), 1));
		Wood(C("stumb2"), Shape::EDGES, "[[57,0],[-62,0],[-53,-73],[-44.35,-156.05],[41,-156.05]]");
	}
};

// ---- Level_06
struct Level_06 : Level {
	Level_06(Library *l) : Level(l, 6) {
		Init();

		SetViewPoint(frame.x0,0.5,-230);
		SetViewPoint(180,0.5,-230);
		SetViewPoint(550,0.3,-230);
		SetViewPoint(frame.x1,0.3,-230);
		Checkpoint(Point(-55,-319));
		Land(C("land1"), "[[1409.2,95],[-759.8,95],[-759.8,0],[1415.2,0]]");
		Land(C("land2"), "[[135.5,0],[124.25,100],[3.75,100],[0,0]]");
		Land(C("land3"), "[[588,99],[10,99],[0,0],[588,0]]");
		Wood(C("wood0"), Shape::POLYGON, "[[[74.2,-403.95],[81.1,-232.5],[-7.5,-232.5],[-12.3,-403.95]],[[81.7,-155.5],[81.7,-141.45],[79.6,-81.5],[-11.35,-81.5],[-8.65,-155.5]]]");
		CreateLedge(C("wood0"), "[[-85.75,-88.5],[-11.1,-88.5]]");
		CreateLedge(C("wood0"), "[[81.7,-155.5],[166.2,-155.5]]");
		CreateNinja(C("ninja1"), -1000, -210, -1);
		if(checkpoint == 0)
		{
			CreateDoor(C("door1"), CreateSwitch(C("button1"), -1));
		}
		else
		{
			Remove(C("door1"));
		}
		b2Body *_loc1_ = CreateSpriteBody(C("plank1"), b2_dynamicBody, {0.75,0.8,0}, false, Shape::POLYGON, "[[[150,-7.5],[150,7.5],[-150,7.5],[-150,-7.5]]]");
		b2RevoluteJoint *_loc2_ = (b2RevoluteJoint *)Joint(e_revoluteJoint, _loc1_, ground, false, false, {_loc1_->GetPosition()});
		_loc2_->SetLimits(-PI / 12,PI / 12);
		_loc2_->EnableLimit(true);
		Wood(C("wood1"), Shape::POLYGON, "[[[37.85,-416.95],[37.85,-309],[-54.1,-309],[-57.4,-416.95]],[[40.9,-222],[40.85,-222],[-51.9,-237],[39.75,-237]],[[-51.9,-237],[40.85,-222],[57.35,0],[-44.65,0]]]");
		CreateLedge(C("wood1"), "[[39.75,-237],[119.35,-237]]");
		Wood(C("wood2"), Shape::EDGES, "[[43.3,-161.35],[43.6,-153.85],[-49.5,-153.85],[-49.5,-146.85],[-130.5,-146.95],[-130.5,-161.95],[-49.5,-161.95],[-49.5,-409.95],[33.75,-409.95],[43.25,-161.75]]");
		Wood(C("wood2"), Shape::EDGES, "[[49.5,0],[-49.5,0],[-49.5,-86.95],[46.15,-87]]");
		CreateSlider(C("hide1"), 1, 1, nullptr, 1.2);
		CreateSlider(C("hide2"), 1, 0, nullptr, 1.2);
		CreateSlider(C("hide3"), 1, 1, nullptr, 1.2);
		CreateRollBox(C("roll1"), 11, 370, -1);
		CreateRollBox(C("roll2"), 0, 0, 0);
		CreateRollBox(C("roll3"), 0, 0, 0);
		CreateWater(C("water1"));
		Wood(C("stumb2"), Shape::EDGES, "[[8.25,101],[19.25,0],[108.85,0],[115.7,156],[0,156]]");
		Wood(C("stumb3"), Shape::EDGES, "[[58.05,-130.15],[82.3,-71.55],[-72.7,-71.55],[-58.75,-118.65],[-53.2,-156.45],[-53.55,-156.45],[-53.2,-156.45],[-53.1,-156.95],[-53.2,-156.45],[50.05,-156.45]]");
	}
};

// ---- Level_07
struct Level_07 : Level {
	Level_07(Library *l) : Level(l, 7) {
		Init();

		SetViewPoint(frame.x0,0.3,-230);
		SetViewPoint(-705,0.4,-230);
		SetViewPoint(frame.x1,0.4,-230);
		Checkpoint(Point(-705,-320));
		Checkpoint(Point(360,-242));
		Land(C("land1"), "[[3076.2,100],[-189,100],[-189,0],[3076.2,0]]");
		Wood(C("stumb1"), Shape::EDGES, "[[63.2,86],[-63.25,86],[-51.8,0],[52.2,0],[58.7,59]]");
		Wood(C("wood1"), Shape::EDGES, "[[46.65,-306.5],[-52.75,-306.5],[-54.6,-404.45],[44.9,-404.45]]");
		Wood(C("wood1"), Shape::EDGES, "[[54.9,-44.45],[60.3,0],[-60.3,0],[-56.1,-17.5],[-49.6,-89.95],[-49.6,-137.45],[-51.4,-234.5],[47.9,-234.5],[49.9,-119.45]]");
		b2Body *_loc1_ = Wood(C("stumb2"), Shape::POLYGON, "[[[54.8,-114.8],[56.6,-101.25],[-48.45,-101.25],[-46.25,-113.4],[-44.15,-114.85]]]");
		b2Body *_loc2_ = CreateSpriteBody(C("5="), b2_dynamicBody, {0.5,0.3,0}, false, Shape::POLYGON, "[[[1.1,-6.75],[7,-2.9],[7,9.15],[-169.2,9.15],[-169.2,-6.75]]]");
		Joint(e_revoluteJoint, _loc1_, _loc2_, false, false, {_loc2_->GetPosition()});
		CreateLedge(C("wood1"), "[[-114.6,-83.5],[-50.2,-83.5]]");
		CreateSlider(C("hide1"), -1, 0, CreateButton(C("button1"), -1), 1);
		CreateSpriteBody(C("beam1"), b2_dynamicBody, {0.5,0.3,0}, false, Shape::CIRCLE, "[85]");
		CreateRollBox(C("roll1"), -190, C("wood2")->x(), -1);
		CreateNinja(C("ninja1"), -1275, -840, 1);
		Wood(C("wood2"), Shape::POLYGON, "[[[40.95,-158.5],[49.25,0],[-44.25,0],[-47.4,-158.5]],[[43.75,-413.95],[38.4,-264.45],[-44.25,-413.95]],[[38.4,-264.45],[38.55,-235.5],[-48.9,-235.5],[-49.25,-253.45],[-44.25,-413.95]]]");
		Wood(C("wood3"), Shape::POLYGON, "[[[23.75,-332.45],[26.3,-233.5],[-55.35,-233.5],[-60.25,-408.95],[20.75,-408.95]],[[28.25,-156.5],[28.75,-137.45],[-59.75,-107.95],[-58.05,-156.5]],[[-59.75,-107.95],[28.75,-137.45],[37.25,0],[-65.75,0]]]");
		CreateLedge(C("wood2"), "[[44.85,-84.5],[100.55,-84.5]]");
		CreateSlider(C("hide2"), 1, 0, CreateSwitch(C("button2"), 1));
		CreateSlider(C("hide3"), -1, 0, CreateSwitch(C("button3"), -1));
		CreateSaw(C("blade1"), 486, 844, -1);
	}
	void Update() override {
		Level::Update();
		if(C("beam1")->y() > frame.y1 && player->sprite->x() < 300)
		{
			NeedReset();
		}
	}
};

// ---- Level_08
struct Level_08 : Level {
	Level_08(Library *l) : Level(l, 8) {
		Init();

		SetViewPoint(frame.x0,0.4,-230);
		SetViewPoint(-15,0.5,-230);
		SetViewPoint(frame.x1,0.5,-230);
		Checkpoint(Point(-15,-319));
		Checkpoint(Point(593,-94));
		Land(C("land1"), "[[1158.95,99],[0,99],[0,0],[1166.95,0]]");
		Land(C("land2"), "[[2126.75,100],[7.6,100],[0,0],[2126.75,0]]");
		Wood(C("stumb1"), Shape::EDGES, "[[58.4,-0.95],[-50.1,-1],[-43.05,-75.75],[54.55,-75.75]]");
		CreateLedge(C("stumb1"), "[[118.2,-0.9],[58.4,-0.9]]");
		CreateLedge(C("stumb1"), "[[54.55,-75.75],[131.45,-75.75]]");
		Wood(C("stumb2"), Shape::EDGES, "[[102.85,15],[12.25,15],[20.1,86.55],[27.1,131.55],[32.6,157.05],[-102.9,157.05],[-92.9,68.55],[-85.9,0],[102.85,0]]");
		CreateSlider(C("hide1"), -1, 0, CreateButton(C("button1"), -1), 5);
		CreateRollBox(C("roll1"), -1115, -700, 1);
		CreateWater(C("water1"));
		Wood(C("wood1"), Shape::EDGES, "[[55.95,-308.95],[-36.6,-308.95],[-39.75,-409.45],[61.7,-409.45]]");
		Wood(C("wood1"), Shape::EDGES, "[[54.5,-143],[60.25,6],[-50.4,6],[-38.75,-159.55],[-38.75,-161],[-38.65,-161],[-36.1,-219],[-123.25,-219],[-123.25,-234],[51.65,-234],[54.55,-143]]");
		Wood(C("wood2"), Shape::EDGES, "[[-49.55,177.45],[-42.9,-10],[54.4,-10],[48.65,149.05],[50.55,214.5],[133.2,214.5],[133.2,229.5],[50.1,229.5],[53.2,333.55],[-56.55,333.55],[-51.2,192.45]]");
		CreateLedge(C("wood1"), "[[54.05,-158],[476.45,-158]]");
		CreateLedge(C("wood2"), "[[-471.75,177.45],[-49.55,177.45]]");
		CreateLedge(C("wood2"), "[[-471.75,328.45],[-56.2,328.45]]");
		CreateDoor(C("door1"), CreateButton(C("button2"), -1), 7);
		CreateRollBox(C("roll2"), 130, 460, 1);
		b2Body *_loc1_ = CreateSpriteBody(C("board1"), b2_dynamicBody, {0.5,0.4,0}, false, Shape::POLYGON, "[[[75,-7.5],[75,7.5],[-75,7.5],[-75,-7.5]]]");
		b2Body *_loc2_ = CreateSpriteBody(C("board2"), b2_dynamicBody, {0.5,0.4,0}, false, Shape::POLYGON, "[[[75,-7.5],[75,7.5],[-75,7.5],[-75,-7.5]]]");
		b2RevoluteJoint *_loc3_ = (b2RevoluteJoint *)Joint(e_revoluteJoint, _loc1_, ground, false, false, {_loc1_->GetPosition()});
		b2RevoluteJoint *_loc4_ = (b2RevoluteJoint *)Joint(e_revoluteJoint, _loc2_, ground, false, false, {_loc2_->GetPosition()});
		_loc3_->SetLimits(-PI / 6,0);
		_loc4_->SetLimits(0,PI / 6);
		_loc3_->EnableLimit(true);
		_loc4_->EnableLimit(true);
		Wood(C("stumb3"), Shape::EDGES, "[[54,-27.95],[57.5,0],[-57.5,0],[-50.5,-117.95],[-48.4,-254.45],[46.65,-254.45]]");
		CreateNinja(C("ninja1"), 658, int(1500 - 1));
	}
	void Update() override {
		Level::Update();
		if(player->sprite->x() > C("wood2")->x())
		{
			Achievement(this, 4);
		}
	}
};

// ---- Level_09
struct Level_09 : Level {
	Button * f_sq = nullptr; // §+%§
	Saw * f_2E = nullptr; // §4J§
	Level_09(Library *l) : Level(l, 9) {
		Init();

		SetViewPoint(frame.x0,0.5,-230);
		SetViewPoint(C("wood3")->x(),0.35,-230);
		SetViewPoint(120,0.65,-230);
		SetViewPoint(250,0.4,-230);
		SetViewPoint(frame.x1,0.4,-230);
		Checkpoint(Point(-256,-168));
		Checkpoint(Point(200,-318));
		Land(C("land1"), "[[1891.4,55.5],[1887.85,99],[0,99],[0,0],[1897.85,0]]");
		Land(C("land2"), "[[623.95,101],[10,101],[0,0],[623.95,0]]");
		Wood(C("wood1"), Shape::POLYGON, "[[[49.25,-410.45],[49.25,-310.45],[-54.45,-310.45],[-57.75,-410.45]],[[49.25,-236.45],[49.25,-217.45],[-49.75,-169.95],[-51.95,-236.45]],[[-49.75,-169.95],[49.25,-217.45],[53.55,-85.45],[-52.9,-85.5]]]");
		Wood(C("wood3"), Shape::POLYGON, "[[[58.05,-406.45],[53.05,-206.95],[-39.95,-406.45]],[[53.05,-206.95],[53.05,-158.5],[-44.95,-176.95],[-39.95,-406.45]],[[-45.9,-158.5],[-44.95,-176.95],[53.05,-158.5]],[[54.65,-83.5],[59.55,0],[-55.55,0],[-49.95,-83.5]]]");
		Wood(C("wood4"), Shape::POLYGON, "[[[49,-410.95],[45.35,-309.45],[-47.4,-309.45],[-47.25,-322.95],[-42.25,-410.95]],[[44.5,-235.5],[47.5,0],[-49,0],[-49,-189.7],[-48.4,-235.5]]]");
		Wood(C("wood5"), Shape::EDGES, "[[51.95,-86.5],[-51,-86.5],[-47,-259.95],[-47,-409.95],[48,-409.95]]");
		CreateLedge(C("wood1"), "[[-110.7,-160.5],[-50.1,-160.5]]");
		CreateLedge(C("wood1"), "[[-120.95,-85.5],[-52.9,-85.5]]");
		CreateLedge(C("wood2"), "[[-53.7,-158],[42.9,-158]]");
		CreateLedge(C("wood2"), "[[-52.75,-83],[44.7,-83]]");
		CreateLedge(C("plank1"), "[[-365.3,0],[365.3,0]]");
		CreateLedge(C("wood4"), "[[-128.5,-235.45],[-48.4,-235.45]]");
		CreateLedge(C("wood4"), "[[44.5,-235.5],[115.25,-235.45]]");
		f_sq = CreateSwitch(C("button1"), -1);
		CreateRollBox(C("roll1"), -1018, -388, 1);
		CreateNinja(C("ninja1"), -1018, -360, -1);
		CreateNinja(C("ninja2"), -1018, -360, -1);
		CreateNinja(C("ninja3"), -1018, -360, -1);
		CreateStaticBox(C("static1"));
		CreateStaticBox(C("static2"));
		CreateSlider(C("hide1"), 1, 0, CreateButton(C("button3"), -1), 2.5);
		CreateSlider(C("hide2"), -1, 0, CreateButton(C("button2"), 1), 4.5);
		b2Body *_loc1_ = CreateSpriteBody(C("gapPlat1"), b2_dynamicBody, {2,0.4,0}, false, Shape::POLYGON, "[[[50,0],[50,15],[-50,15],[-50,0]]]");
		b2Body *_loc2_ = CreateSpriteBody(C("gapPlat2"), b2_dynamicBody, {2,0.4,0}, false, Shape::POLYGON, "[[[50,0],[50,15],[-50,15],[-50,0]]]");
		_loc1_->SetLinearDamping(2);
		_loc1_->SetAngularDamping(2);
		_loc2_->SetLinearDamping(2);
		_loc2_->SetAngularDamping(2);
		Rope(Point(218,-382), Point(1118,-382), 7, 1);
		Rope(Point(C("gapPlat1")->x() - 45,C("gapPlat1")->y() + 7.5), Point(475.14,-382 - 4), _loc1_, BodyAt(V(Point(475.14,-382))), 2, 1);
		Rope(Point(C("gapPlat1")->x() + 45,C("gapPlat1")->y() + 7.5), Point(603.71,-382), _loc1_, BodyAt(V(Point(603.71,-382))), 2, 1);
		Rope(Point(C("gapPlat2")->x() - 45,C("gapPlat2")->y() + 7.5), Point(732.29,-382), _loc2_, BodyAt(V(Point(732.29,-382))), 2, 1);
		Rope(Point(C("gapPlat2")->x() + 45,C("gapPlat2")->y() + 7.5), Point(860.86,-382 - 4), _loc2_, BodyAt(V(Point(860.86,-382))), 2, 1);
		CreateWater(C("water1"));
	}
	void Update() override {
		Level::Update();
		if(f_sq->on && !f_2E)
		{
			f_2E = CreateSaw(C("blade1"), -980, -399, -1);
		}
	}
};

// ---- Level_10
struct Level_10 : Level {
	Level_10(Library *l) : Level(l, 10) {
		Init();

		SetViewPoint(frame.x0,0.3,-230);
		SetViewPoint(7,0.3,-230);
		SetViewPoint(345,0.7,-230);
		SetViewPoint(735,0.4,-230);
		SetViewPoint(frame.x1,0.4,-230);
		Checkpoint(Point(-55,-320));
		Land(C("land1"), "[[1640.95,100],[0.05,100],[0.05,0],[1650.95,0]]");
		Land(C("land2"), "[[1755.8,98],[12.05,98],[0.1,0],[1755.8,0]]");
		Wood(C("wood1"), Shape::POLYGON, "[[[50.7,-405.95],[46.95,-204.95],[-47.5,-204.95],[-52.25,-405.95]],[[47.8,-64],[49.7,0],[-53.75,0],[-51.15,-64]]]");
		Wood(C("wood2"), Shape::EDGES, "[[43.75,-205],[-49.45,-205],[-45.5,-404.95],[47.9,-404.95]]");
		b2Body *_loc1_ = Wood(C("wood2"), Shape::EDGES, "[[50,0],[-60,0],[-53.15,-114],[-675,-114],[-675,-129],[45.15,-129]]");
		b2Body *_loc2_ = CreateSpriteBody(C("wood2"), b2_staticBody, {0,0.4,0}, false, Shape::POLYGON, "[[[-281,-114],[-269,-114],[-269,-96.75],[-281,-96.75]]]");
		SetCollide({_loc2_}, 0, Cat::MOVING, Cat::ALL & ~Cat::WOOD);
		CreateDoor(C("door1"), CreateSwitch(C("button1"), -1));
		CreateSpriteBody(C("beam1"), b2_dynamicBody, {0.75,0.4,0.4}, false, Shape::CIRCLE, "[85]");
		b2Body *_loc3_ = CreateSpriteBody(C("plank1"), b2_dynamicBody, {1,0.4,0}, false, Shape::POLYGON, "[[[7.5,70],[-7.5,70],[-7.5,-65],[7.5,-65]]]");
		b2RevoluteJoint *_loc4_ = (b2RevoluteJoint *)Joint(e_revoluteJoint, _loc1_, _loc3_, false, false, {_loc3_->GetPosition()});
		Wood(C("wood3"), Shape::POLYGON, "[[[49.7,-406.45],[49.7,-307],[-47.35,-307],[-45.25,-406.45]],[[51.4,-234],[58.2,0],[-51.75,-96.45],[-48.85,-234]],[[-58.25,0],[-51.75,-96.45],[58.2,0]]]");
		CreateLedge(C("wood3"), "[[-112.5,-83],[-52.65,-83]]");
		CreateSlider(C("hide1"), -1, 0, CreateSwitch(C("button3"), 1));
		CreateNinja(C("ninja1"), C("wood3")->x(), C("wood5")->x(), -1);
		CreateRollBox(C("roll1"), 563, C("wood1")->x());
		Wood(C("wood5"), Shape::EDGES, "[[44.15,-307],[-43.05,-307],[-42.15,-342.45],[-38.65,-405.95],[47.65,-405.95]]");
		Wood(C("wood5"), Shape::EDGES, "[[39.35,-158],[39.4,-158],[39.45,-143],[39.4,-143],[44.85,0],[-47.65,0],[-47.65,-132.25],[-45,-234],[41.6,-234],[39.35,-171.45]]");
		CreateLedge(C("wood5"), "[[41.6,-234],[101.1,-234]]");
		CreateLedge(C("wood5"), "[[39.4,-158],[101.1,-158]]");
		CreateLedge(C("wood5"), "[[41.7,-83],[131.6,-83]]");
		CreateSlider(C("hide3"), -1, 1, nullptr, 0.5)->speed = 2;
		CreateSlider(C("hide5"), -1, 1, nullptr, 0.5)->speed = 2;
		Wood(C("wood6"), Shape::EDGES, "[[48.35,-84],[-51.25,-84],[-50.05,-220],[-50,-220],[-49.7,-235],[-49.75,-235],[-46.25,-405.95],[44.75,-405.95],[44.75,-187.45]]");
		CreateLedge(C("wood6"), "[[-221.45,-235],[-49.7,-235]]");
		CreateWater(C("water1"));
	}
	void Update() override {
		Level::Update();
		if(player->sprite->x() > C("wood2")->x())
		{
			Achievement(this, 5);
		}
	}
};

// ---- Level_11
struct Level_11 : Level {
	b2Body * f_plank1Body = nullptr; // b2Body
	b2Body * f_plank2Body = nullptr; // b2Body
	b2RevoluteJoint * f_plank1Joint = nullptr; // b2RevoluteJoint
	b2RevoluteJoint * f_plank2Joint = nullptr; // b2RevoluteJoint
	Button * f_mlt = nullptr; // §+%§
	Ninja * f_nj1 = nullptr; // §23§
	float f_0at = 0; // Number
	Level_11(Library *l) : Level(l, 11) {
		Init();

		SetViewPoint(frame.x0,0.4,-230);
		SetViewPoint(-690,0.4,-230);
		SetViewPoint(-320,0.3,-230);
		SetViewPoint(800,0.3,-230);
		SetViewPoint(C("wood3")->x(),0.5,-230);
		SetViewPoint(frame.x1,0.5,-230);
		Checkpoint(Point(-365,-320));
		Checkpoint(Point(1245,-320));
		Land(C("land1"), "[[1020.15,44.5],[1017.95,98],[0,98],[0,0],[1027.95,0]]");
		Land(C("land2"), "[[1435.85,102],[10,102],[0,0],[1435.85,0]]");
		Wood(C("wood1"), Shape::EDGES, "[[55,-84.5],[-51.6,-84.5],[-50.6,-94.95],[-44.1,-408.95],[43.85,-408.95]]");
		Wood(C("wood2"), Shape::EDGES, "[[39.85,-308],[-55.75,-308],[-59.95,-410.95],[33.5,-410.95]]");
		Wood(C("wood2"), Shape::EDGES, "[[115,-220],[45.25,-220],[52.5,-101.45],[59.5,0],[-54.5,0],[-47.95,-114],[-52.2,-220],[-95,-220],[-95,-235],[115,-235]]");
		Wood(C("wood3"), Shape::EDGES, "[[91,0],[94.45,100.45],[3.4,100.45],[3.4,0]]");
		Wood(C("wood3"), Shape::EDGES, "[[161,188.45],[97.45,188.45],[106.75,337.95],[103.6,339.15],[99.8,351.7],[98.15,365.05],[100.2,409.45],[0,409.45],[3.15,188.5],[-69.2,188.5],[-69.2,173.5],[161,173.45]]");
		Wood(C("wood4"), Shape::EDGES, "[[50.65,-160],[-47.2,-160],[-45.5,-188.95],[-54.5,-411.45],[48,-411.45],[48,-207.95]]");
		Wood(C("wood4"), Shape::EDGES, "[[62.5,0],[-62.5,0],[-52.2,-85],[55.2,-85]]");
		CreateLedge(C("wood1"), "[[49.8,-235.5],[142.1,-235.5]]");
		CreateLedge(C("wood1"), "[[-130.75,-84.5],[-51.6,-84.5]]");
		Button *_loc1_ = CreateButton(C("button1"), -1);
		CreateSlider(C("hide1"), 1, 0, _loc1_, 2.5);
		CreateSlider(C("hide2"), 1, 0, _loc1_, 2.5)->light = false;
		CreateDoor(C("door1"), CreateSwitch(C("button3"), 1));
		f_mlt = CreateSwitch(C("button4"), 1);
		CreateDoor(C("door2"), f_mlt);
		f_plank1Body = CreateSpriteBody(C("plank1"), b2_dynamicBody, {3,0.4,0}, false, Shape::POLYGON, "[[[70,0],[70,15],[-70,15],[-70,0]]]");
		b2Body *_loc2_ = CreateSpriteBody(C("nail1"), b2_dynamicBody, {3,0,0}, true, Shape::CIRCLE, "[10]");
		Rope(Point(C("plank1")->x() - 60,C("plank1")->y()), Point(C("nail1")->x(),C("nail1")->y()), f_plank1Body, _loc2_, 1, 1);
		Rope(Point(C("plank1")->x() + 60,C("plank1")->y()), Point(C("nail1")->x(),C("nail1")->y()), f_plank1Body, _loc2_, 1, 1);
		Rope(Point(C("plank1")->x(),C("plank1")->y() - 75), Point(C("plank1")->x(),-550), _loc2_, ground, 1, 1);
		f_plank2Body = CreateSpriteBody(C("plank2"), b2_dynamicBody, {3,0.4,0}, false, Shape::POLYGON, "[[[70,0],[70,15],[-70,15],[-70,0]]]");
		b2Body *_loc3_ = CreateSpriteBody(C("nail2"), b2_dynamicBody, {3,0,0}, true, Shape::CIRCLE, "[10]");
		Rope(Point(C("plank2")->x() - 60,C("plank2")->y()), Point(C("nail2")->x(),C("nail2")->y()), f_plank2Body, _loc3_, 1, 1);
		Rope(Point(C("plank2")->x() + 60,C("plank2")->y()), Point(C("nail2")->x(),C("nail2")->y()), f_plank2Body, _loc3_, 1, 1);
		Rope(Point(C("plank2")->x(),C("plank2")->y() - 75), Point(C("plank2")->x(),-550), _loc3_, ground, 1, 1);
		f_plank1Body->SetTransform(b2Vec2(279.2 / SCALE,-269 / SCALE),-30 * PI / 180);
		f_plank2Body->SetTransform(b2Vec2(569 / SCALE,-269 / SCALE),30 * PI / 180);
		Wood(C("stumb1"), Shape::EDGES, "[[165,189.95],[45,189.95],[45,249.95],[-56.4,249.95],[-53.85,189.95],[-175,189.95],[-175,174.95],[165,174.95]]");
		CreateWater(C("water1"));
	}
	void Update() override {
		Level::Update();
		float _loc1_ = std::asin((C("plank1")->x() - 117) / 225) * 180 / PI;
		if(std::fabs(_loc1_) < 5)
		{
			f_plank1Body->SetLinearVelocity(b2Vec2(6.44 * (f_plank1Body->GetLinearVelocity().x > 0 ? 1 : -1),f_plank1Body->GetLinearVelocity().y));
		}
		float _loc2_ = std::asin((C("plank2")->x() - 731) / 225) * 180 / PI;
		if(std::fabs(_loc2_) < 5)
		{
			f_plank2Body->SetLinearVelocity(b2Vec2(6.44 * (f_plank2Body->GetLinearVelocity().x > 0 ? 1 : -1),f_plank2Body->GetLinearVelocity().y));
		}
		if(checkpoint == 2 && !f_nj1)
		{
			f_ltN();
		}
		if((!f_mlt->on) && (f_nj1) && !f_nj1->alive)
		{
			f_0at += DT;
			if(f_0at > 2)
			{
				f_ltN();
				f_nj1->score = 0;
			}
		}
	}
	void f_ltN() {

		C("ninja1")->set_x(1257);
		C("ninja1")->set_y(-93);
		f_nj1 = CreateNinja(C("ninja1"), 1340, 2130);
		if (f_nj1) SetCollide({f_nj1->body}, 0, Cat::ALL, Cat::ALL & ~Cat::WOOD);
		f_0at = 0;
	}
};

// ---- Level_12
struct Level_12 : Level {
	Ninja * f_nj1 = nullptr; // §23§
	Ninja * f_nj2 = nullptr; // §23§
	RollBox * f_06 = nullptr; // §[O§
	float f_c = 0; // Number
	Button * f_sq = nullptr; // §+%§
	Level_12(Library *l) : Level(l, 12) {
		Init();

		SetViewPoint(frame.x0,0.4,-230);
		SetViewPoint(C("wood1")->x(),0.35,-230);
		SetViewPoint(-200,0.65,-230);
		SetViewPoint(-95,0.4,-230);
		SetViewPoint(frame.x1,0.4,-230);
		Checkpoint(Point(-120,-243));
		Checkpoint(Point(695,-94));
		Land(C("land1"), "[[3966.2,97],[0.55,97],[0.55,0],[3966.2,0]]");
		Wood(C("wood1"), Shape::POLYGON, "[[[72.35,-406.95],[75.25,-233],[-11.35,-283.45],[-16.35,-406.95]],[[-13.1,-233],[-11.35,-283.45],[75.25,-233]],[[76.5,-158],[77.85,-75.8],[-16.85,-125.45],[-15.7,-158]],[[-19.4,-75.8],[-16.85,-125.45],[77.85,-75.8]]]");
		Wood(C("wood2"), Shape::POLYGON, "[[[39.15,-404.95],[33.2,-232],[-53.5,-232],[-52.05,-293.45],[-46.55,-404.95]],[[42.95,0],[-59.05,0],[-55.3,-157],[36,-157]]]");
		Wood(C("wood3"), Shape::POLYGON, "[[[50,-404.45],[49.05,-306.4],[-42.75,-306.4],[-37.5,-404.45]],[[48.3,-231.45],[48,-198.4],[-59.65,2.05],[-46.75,-231.45]],[[48,2.05],[-59.65,2.05],[48,-198.4]]]");
		Wood(C("wood5"), Shape::EDGES, "[[-50.9,-76.3],[-41.4,-234],[45.8,-234],[55.75,0],[-39.25,0],[-41.75,-55.25],[-45.55,-72.95]]");
		CreateSpriteBody(C("<4"), b2_staticBody, {0,0.4,0}, false, Shape::POLYGON, "[[[304.85,0],[304.5,15],[-305.6,15],[-305.6,0]]]");
		CreateLedge(C("wood1"), "[[-84.15,-83],[-19.05,-83]]");
		CreateLedge(C("wood3"), "[[-114.45,-156.45],[-50.9,-156.45]]");
		CreateLedge(C("wood3"), "[[-120.95,-81.45],[-55.05,-81.4]]");
		CreateSaw(C("blade1"), C("blade1")->x(), C("blade2")->x());
		CreateSaw(C("blade2"), C("blade1")->x(), C("blade2")->x());
		f_sq = CreateSwitch(C("button1"), -1);
		CreateDoor(C("door1"), f_sq);
		CreateRollBox(C("roll1"), -772, -226);
		f_nj1 = CreateNinja(C("ninja1"), -80, 360, -1);
		f_nj2 = CreateNinja(C("ninja2"), -80, 360, -1);
		if(checkpoint < 2 && f_nj1 && f_nj2)
		{
			f_nj1->body->SetType(b2_staticBody);
			f_nj2->body->SetType(b2_staticBody);
		}
		CreateSlider(C("hide1"), 1, 0, nullptr, 4);
		CreateSlider(C("hide2"), -1, 1, nullptr, 2);
		CreateSlider(C("hide3"), 1, 0, nullptr, 2);
	}
	void Update() override {
		Level::Update();
		if(checkpoint == 1)
		{
			if(f_nj1 && f_nj2 && (player->sprite->x() > 50) && (f_nj1->alive) && f_nj1->body->GetType() == b2_staticBody)
			{
				f_nj1->body->SetType(b2_dynamicBody);
			}
			if(f_nj1 && f_nj2 && !f_nj1->alive && f_nj2->alive && f_nj2->body->GetType() == b2_staticBody)
			{
				f_nj2->body->SetType(b2_dynamicBody);
			}
		}
		if(checkpoint == 2)
		{
			if(!f_06)
			{
				f_3D();
			}
			if((player->sprite->x() < 1500) && (f_06) && !f_06->alive)
			{
				f_c += DT;
				if(f_c > 2)
				{
					f_3D();
					f_06->score = 0;
				}
			}
		}
		if(f_sq->on && player->sprite->x() < -840)
		{
			Achievement(this, 7);
		}
	}
	void f_3D() {

		C("roll2")->set_x(1540);
		C("roll2")->set_y(-93);
		f_06 = CreateRollBox(C("roll2"), 520, 1460, -1);
		if (f_06) SetCollide({f_06->body}, 0, Cat::ALL, Cat::ALL & ~Cat::WOOD);
		f_c = 0;
	}
};

// ---- Level_13
struct Level_13 : Level {
	b2Body * f_q1 = nullptr; // b2Body
	Level_13(Library *l) : Level(l, 13) {
		Init();

		SetViewPoint(frame.x0,0.4,-230);
		SetViewPoint(C("wood1")->x(),0.4,-230);
		SetViewPoint(C("wood2")->x(),0.6,-230);
		SetViewPoint(C("wood3")->x(),0.4,-230);
		SetViewPoint(C("stumb1")->x(),0.2,-230);
		SetViewPoint(frame.x1,0.2,-230);
		Checkpoint(Point(363,-93));
		Land(C("land1"), "[[660.95,98],[-0.15,98],[-0.15,0],[668.95,0],[663.55,51.6]]");
		Land(C("land2"), "[[1205.95,39.7],[1203.2,98],[25.1,98],[10.25,0],[1213.45,0]]");
		Land(C("land3"), "[[380,98],[-175.95,98],[-186.95,0],[380,0]]");
		Wood(C("wood1"), Shape::POLYGON, "[[[54.25,-404.95],[47.75,-200.45],[-47.75,-404.95]],[[47.75,-200.45],[50.2,-157.45],[-41.75,-202.95],[-47.75,-404.95]],[[-43.4,-157.45],[-41.75,-202.95],[50.2,-157.45]],[[54.5,-82.45],[59.25,0],[-49.25,0],[-46.2,-82.45]]]");
		Wood(C("wood2"), Shape::EDGES, "[[42.05,-307],[-56.95,-307],[-63,-403.95],[38,-403.95]]");
		Wood(C("wood2"), Shape::EDGES, "[[104,-231.95],[135,-231.95],[135,-216.95],[46.15,-216.95],[54.75,-81.95],[145.5,-81.95],[145.5,-66.95],[55.7,-66.95],[60,0],[-42.5,0],[-50.5,-202.95],[-52.3,-232],[104,-232]]");
		Wood(C("wood3"), Shape::EDGES, "[[59.4,-85],[-50.7,-85],[-48.95,-144.95],[-139.2,-144.95],[-139.2,-159.95],[-48.5,-159.95],[-48.25,-167.45],[-63.75,-406.95],[42.75,-406.95]]");
		b2Body *_loc1_ = CreateSpriteBody(C("plat1"), b2_dynamicBody, {1,0.4,0}, false, Shape::POLYGON, "[[[50,0],[50,15],[-50,15],[-50,0]]]");
		b2Body *_loc2_ = CreateSpriteBody(C("plat2"), b2_dynamicBody, {1,0.4,0}, false, Shape::POLYGON, "[[[50,0],[50,15],[-50,15],[-50,0]]]");
		b2Body *_loc3_ = CreateSpriteBody(C("plat3"), b2_dynamicBody, {1,0.4,0}, false, Shape::POLYGON, "[[[50,0],[50,15],[-50,15],[-50,0]]]");
		Rope(Point(-685,-142), Point(-562,-142), ground, _loc1_, 2, 1);
		Rope(Point(-472,-142), Point(-161,-142), _loc1_, ground, 3, 1);
		Rope(Point(-690,-217), Point(-356,-217), ground, _loc2_, 3, 1);
		Rope(Point(-266,-217), Point(-165,-217), _loc2_, ground, 2, 1);
		Rope(Point(-692,-292), Point(-562,-292), ground, _loc3_, 2, 1);
		Rope(Point(-472,-292), Point(-168,-292), _loc3_, ground, 3, 1);
		CreateWater(C("water1"));
		CreateWater(C("water2"));
		CreateDoor(C("door1"), CreateSwitch(C("button1"), 1));
		CreateStaticBox(C("static1"));
		CreateStaticBox(C("static2"));
		Wood(C("stumb1"), Shape::EDGES, "[[61.75,159.5],[-52.25,159.5],[-48.8,75],[-44.3,0],[52.1,0]]");
		CreateLedge(C("stumb1"), "[[-119.25,75],[-48.8,75]]");
		CreateLedge(C("stumb1"), "[[-135.2,0],[147.45,0]]");
		CreateSpriteBody(C("beam1"), b2_dynamicBody, {1,0.8,0}, false, Shape::CIRCLE, "[85]");
		CreateNinja(C("ninja1"), 255, 935, -1);
		f_q1 = CreateSpriteBody(C(",C"), b2_dynamicBody, {10,0.4,0}, false, Shape::POLYGON, "[[[90,0],[90,15],[-90,15],[-90,0]]]");
		Rope(Point(C(",C")->x() - 85,C(",C")->y() + 5), Point(C(",C")->x() - 85 + 200,-550), f_q1, ground, 3, 1);
		Rope(Point(C(",C")->x() + 85,C(",C")->y() + 5), Point(C(",C")->x() + 85 + 200,-550), f_q1, ground, 3, 1);
		Wood(C("wood4"), Shape::EDGES, "[[44.45,-96.05],[42.5,0],[-60.5,0],[-54.15,-132.05],[-185.45,-132.05],[-185.45,-147.05],[-53.5,-147.05],[-47.65,-268.95],[50.6,-268.95]]");
	}
	void Update() override {
		Level::Update();
		if(C(",C")->x() > 1375 && C(",C")->x() < 1425)
		{
			if(f_q1->GetLinearVelocity().x > 0)
			{
				f_q1->SetLinearVelocity(b2Vec2(7.56,f_q1->GetLinearVelocity().y));
			}
			if(f_q1->GetLinearVelocity().x < 0)
			{
				f_q1->SetLinearVelocity(b2Vec2(-7.56,f_q1->GetLinearVelocity().y));
			}
		}
		if(C("beam1")->y() > frame.y1 || C("beam1")->x() < C("stumb1")->x() && C("beam1")->y() > -220)
		{
			NeedReset();
		}
	}
};

// ---- Level_14
struct Level_14 : Level {
	Ninja * f_nj1 = nullptr; // §23§
	float f_nj1Delay = 0; // Number
	Level_14(Library *l) : Level(l, 14) {
		Init();

		SetViewPoint(frame.x0,0.4,-230);
		SetViewPoint(C("wood1")->x(),0.4,-230);
		SetViewPoint(-335,0.6,-230);
		SetViewPoint(-215,0.4,-230);
		SetViewPoint(70,0.5,-230);
		SetViewPoint(470,0.2,-230);
		SetViewPoint(870,0.6,-230);
		SetViewPoint(1000,0.4,-230);
		SetViewPoint(frame.x1,0.4,-230);
		Checkpoint(Point(421,-320));
		Checkpoint(Point(973,-93));
		Land(C("land1"), "[[1792.9,100],[0,100],[0,0],[1802.9,0]]");
		Land(C("land2"), "[[1336.5,98],[6.8,98],[0,0],[1336.5,0]]");
		Wood(C("wood1"), Shape::EDGES, "[[41.9,-306.95],[-44.25,-306.95],[-41.75,-404.95],[43.75,-404.95]]");
		Wood(C("wood1"), Shape::EDGES, "[[40.5,-232],[125.5,-232.1],[125.5,-217.1],[40.2,-217.1],[38.25,-111.3],[-49.25,-111.3],[-46.2,-231.95],[40.5,-231.95]]");
		Wood(C("wood2"), Shape::EDGES, "[[48.2,-306],[-36.5,-306],[-33.95,-403.95],[49.65,-403.95]]");
		Wood(C("wood2"), Shape::EDGES, "[[50.65,-30.25],[53.9,0],[-53.9,0],[-49.85,-28],[-43.1,-99.25],[-39,-215.95],[-122.4,-215.95],[-122.4,-230.95],[47.1,-231],[46.9,-84.5]]");
		Wood(C("wood5"), Shape::EDGES, "[[53.2,-309.45],[-41.95,-309.45],[-37.25,-407.45],[56.75,-407.45]]");
		Wood(C("wood5"), Shape::EDGES, "[[49.75,-214.45],[51.75,0],[-56.3,0],[-53.45,-69.5],[-45.5,-234.5],[50.5,-234.5]]");
		Wood(C("wood3"), Shape::EDGES, "[[51.05,-84.45],[-50,-84.45],[-46.75,-136.45],[-46.75,-284.95],[-52.25,-407.45],[41.25,-407.45],[46.75,-268.95],[46.75,-169.95]]");
		Wood(C("wood4"), Shape::EDGES, "[[3.9,-226.95],[-3.25,-407.45],[98.25,-407.45],[95.45,-226.95]]");
		Wood(C("wood4"), Shape::EDGES, "[[103.25,-106.95],[109.75,0],[13,0],[14.15,-27.75],[11.2,-51.3],[7.55,-66.3],[4.75,-69.9],[1.1,-69],[4.6,-152.1],[99.85,-152.1]]");
		CreateLedge(C("wood1"), "[[-119.7,-157],[-48.1,-157]]");
		CreateLedge(C("wood2"), "[[47,-155.95],[98.1,-155.95]]");
		CreateLedge(C("wood2"), "[[47.15,-80.95],[108.6,-80.95]]");
		CreateLedge(C("wood5"), "[[-114.25,-84.5],[-52.7,-84.5]]");
		CreateLedge(C("wood5"), "[[-100.25,-159.5],[-49.1,-159.5]]");
		CreateLedge(C("wood3"), "[[47.65,-151.45],[184.75,-151.45]]");
		CreateLedge(C("wood4"), "[[-129.75,-151.95],[4.6,-152.1]]");
		CreateSpriteBody(C("beam1"), b2_dynamicBody, {1,0.8,0}, false, Shape::CIRCLE, "[85]");
		CreateDoor(C("door1"), CreateButton(C("button1"), -1), 2)->joint->SetMotorSpeed(4);
		CreateWater(C("water1"));
		CreateSlider(C("hide1"), 1, 0, CreateSwitch(C("button2"), 1));
		CreateSlider(C("hide2"), 1, 1, nullptr, 1);
		CreateSlider(C("hide3"), 1, 0, nullptr, 1);
		CreateDoor(C("door2"), CreateSwitch(C("button3"), -1));
		CreateRollBox(C("roll1"), C("wood2")->x(), C("wood5")->x(), -1);
		CreateRollBox(C("roll2"), C("wood2")->x(), C("wood5")->x(), 1);
	}
	void Update() override {
		Level::Update();
		if(checkpoint == 2)
		{
			if(!f_nj1)
			{
				f_ltN();
			}
			if((f_nj1) && !f_nj1->alive)
			{
				f_nj1Delay += DT;
				if(f_nj1Delay > 2)
				{
					f_ltN();
					f_nj1->score = 0;
				}
			}
		}
		if(player->sprite->x() > C("wood3")->x() && player->sprite->y() < -210 && (player->landedNow))
		{
			Achievement(this, 8);
		}
	}
	void f_ltN() {

		C("ninja1")->set_x(1500);
		C("ninja1")->set_y(-93);
		f_nj1 = CreateNinja(C("ninja1"), 1025, 1428, -1);
		if (f_nj1) SetCollide({f_nj1->body}, 0, Cat::ALL, Cat::ALL & ~Cat::WOOD);
		f_nj1Delay = 0;
	}
};

// ---- Level_15
struct Level_15 : Level {
	BossBox * f_45 = nullptr; // BossBox
	Level_15(Library *l) : Level(l, 15) {
		Init();

		SetViewPoint(frame.x0,0.5,240);
		SetViewPoint(frame.x1,0.5,240);
		Land(C("land1"), "[[328.5,99.55],[-328.45,99.55],[-328.45,0],[328.5,0]]");
		f_45 = CreateBossBox(C("%>"), 100, 540, 0);
		SOUND.Music("Boss", false);
	}
};

} // namespace

Level *CreateLevel2(Library *lib, int id) {
	switch (id) {
	case 1: return new Level_01(lib);
	case 2: return new Level_02(lib);
	case 3: return new Level_03(lib);
	case 4: return new Level_04(lib);
	case 5: return new Level_05(lib);
	case 6: return new Level_06(lib);
	case 7: return new Level_07(lib);
	case 8: return new Level_08(lib);
	case 9: return new Level_09(lib);
	case 10: return new Level_10(lib);
	case 11: return new Level_11(lib);
	case 12: return new Level_12(lib);
	case 13: return new Level_13(lib);
	case 14: return new Level_14(lib);
	case 15: return new Level_15(lib);
	}
	return nullptr;
}

BossBox *LevelBossBox(Level *level) { return level && level->id == 15 && VOLUME == 2 ? ((Level_15 *)level)->f_45 : nullptr; }

// the classes' addFrameScript calls (stops, and the loops by their labels)
void SetupFrameScripts2(Library *lib) {
	DisplayObject::clear_frame_scripts();
	auto set = [&](const char *cls, DisplayObject::FrameScript fn) {
		if (Symbol *s = lib->by_class(cls)) DisplayObject::set_frame_script(s, fn);
	};
	auto stops = [&](const char *cls, std::initializer_list<int> frames) {
		std::vector<int> v(frames);
		set(cls, [v](DisplayObject *o, int f) {
			for (int x : v)
				if (f == x) o->stop();
		});
	};
	set("PlayerBall", [](DisplayObject *o, int f) {
		if (f == 1 || f == 89 || f == 133 || f == 146) o->stop();
		if (f == 39 || f == 44 || f == 113) o->goto_and_stop("base");
		if (f == 64) o->goto_and_play("water");
		if (f == 239) o->goto_and_play("afraid");
	});
	auto box = [](DisplayObject *o, int f) {
		if (f == 1 || f == 146) o->stop();
		if (f == 4 || f == 130) o->goto_and_stop("base");
		if (f == 37) o->goto_and_play("angry");
		if (f == 105) o->goto_and_play("look_around");
		if (f == 122) o->goto_and_play("water");
	};
	set("`G.<9", box);
	set("`G.5D", box);
	stops("CheckFlag", {1, 20});
	stops("`G.31", {1, 2, 3, 4, 5, 6});
	stops("`G.pero2_225", {1, 11});
	stops("`G.pero2_296", {1, 11});
	stops("`G.=1", {1});
	stops("`G.;N", {6});
	stops("`G.1J", {1, 2, 3});
	stops("`G.1-", {1, 11});
	stops("`G.[%", {1});
	stops("`G.@%", {1, 13});
	stops("`G.6H", {1, 2});
	stops("`G.,F", {1, 10});
	stops("`G.0=", {1});
	stops("`G.],", {1, 2, 3});
	stops("`G.%L", {1});
	stops("`G.rb4_ingame_achievement_icon_254", {1});
	set("`G.1I", [](DisplayObject *o, int f) { // the boss's fall: the level is won at its end
		if (f == 45) {
			o->stop();
			if (Level::current) Level::current->Win();
		}
	});
}

} // namespace rb4f

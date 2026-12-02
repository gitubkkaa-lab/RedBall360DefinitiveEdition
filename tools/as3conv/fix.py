import re
p='rb1/levels.cpp'; s=open(p).read()
def rep(a,b,count=1):
    global s
    if a not in s: raise SystemExit('missing: '+a[:80])
    s=s.replace(a,b,count)
rep("\t// Sound carSound\n","")
rep("\t\taddEventListener(Event.REMOVED_FROM_STAGE,onRemovedHandler);\n","")
rep("carSoundChannel = carSound.play(0,int.MAX_VALUE,new SoundTransform(0.8,0));","carSoundChannel.play(snd.car, 0.8f, 0);")
rep("carSoundChannel = null;","")
rep("class Level_8 : public Level {\npublic:\n","class Level_8 : public Level {\npublic:\n\t~Level_8() override { carSoundChannel.stop(); }\n")
rep("\tb2Body *kolesoTrain1Joint = nullptr;","\tb2RevoluteJoint *kolesoTrain1Joint = nullptr;")
rep("\tstd::vector<b2Body *> kolesoBody;","\tstd::vector<std::vector<b2Body *>> kolesoBody;")
rep("\t// SoundTransform transformTrainSound\n","\tstatic constexpr float transformTrainSound = 0.5f;\n")
rep("\t// Timer trainSoundTimer\n","\tint trainSoundTimerFrames = 0, trainSoundTimerCount = 0; // Timer(10000, 2)\n")
rep("\t// TrainSound trainSound\n","")
rep("\t\ttrainSoundTimer.start();\n","")
rep("\t\taddEventListener(Event.REMOVED_FROM_STAGE,onRemovedHandler);\n","")
rep("class Level_11 : public Level {\npublic:\n","class Level_11 : public Level {\npublic:\n\t~Level_11() override { trainSoundChannel.stop(); }\n")
s=s.replace(".push(", ".push_back(")
rep("kolesoBody.push_back(new Array());","kolesoBody.push_back({});")
s=re.sub(r'(kolesoBody\[_loc1_ - 1\]\[[01]\])\.GetPosition', r'\1->GetPosition', s)
s=re.sub(r'(vagonBody\[[^\]]+\])\.GetPosition', r'\1->GetPosition', s)
s=re.sub(r'(killStarBody\[_loc1_\])\.GetPosition', r'\1->GetPosition', s)
s=re.sub(r'myContactListener->has\((killStarBody|killBrevno)\[(\d)\]\)', lambda m: 'myContactListener->has(at(%s, %s))' % (m.group(1), m.group(2)), s)
a=s.index('class Level_11 : public Level {')
b=s.index('\tvoid Update() override {', a)
s=s[:b]+'''	static b2Body *at(const std::vector<b2Body *> &v, size_t i) { return i < v.size() ? v[i] : nullptr; }
	void onTimerSoundHandler() {
		if (soundIs) trainSoundChannel.play(snd.train);
		if (trainSoundChannel) trainSoundChannel.volume(transformTrainSound);
	}
'''+s[b:]
a=s.index('class Level_11 : public Level {')
b=s.index('\t\tLevel::Update();', a)
s=s[:b]+'''		Level::Update();
		// trainSoundTimer: 10 s at the game's 31 frames a second, twice
		if (trainSoundTimerCount < 2 && ++trainSoundTimerFrames >= 310) {
			trainSoundTimerFrames = 0;
			trainSoundTimerCount++;
			onTimerSoundHandler();
		}
'''+s[b+len('\t\tLevel::Update();\n'):]
rep("\t\tif(KingAPI.isHome)\n","\t\tif(true) // KingAPI.isHome: this edition plays all 17 levels\n")
s=s.replace("_loc3_.SetFilterData(_loc1_);","_loc3_->SetFilterData(_loc1_);")
s=s.replace("_loc3_ = _loc3_.m_next;","_loc3_ = _loc3_->GetNext();")
s=s.replace("killStarBody->GetShapeList().SetFilterData(_loc1_);","killStarBody->GetShapeList()->SetFilterData(_loc1_);")
rep("\t\t\tm_sprite.removeChild(luk);","\t\t\tm_sprite->remove_child(C(\"luk\"));")
rep("killLine.x = 387;","C(\"killLine\")->set_x(387);")
rep("killLine.x -= 4;","C(\"killLine\")->set_x(C(\"killLine\")->x() - 4);")
a=s.index("Tweener.addTween(money,{")
b=s.index("});",a)+3
s=s[:a]+'''// Tweener: scale to 0 in 0.3 s, easeOutQuint
			moneyTween = true;'''+s[b:]
rep("class Level_15 : public Level {\npublic:\n","class Level_15 : public Level {\npublic:\n\tbool moneyTween = false;\n\tint moneyFrame = 0;\n")
a=s.index('class Level_15 : public Level {')
b=s.index('\t\tLevel::Update();', a)
s=s[:b]+'''		Level::Update();
		if (moneyTween && moneyFrame < 10) {
			float t = ++moneyFrame / 9.3f; // 0.3 s at 31 frames a second
			if (t > 1) t = 1;
			float e = 1 - powf(1 - t, 5);
			C("money")->set_scale(1 - e, 1 - e);
		}
'''+s[b+len('\t\tLevel::Update();\n'):]
open(p,'w').write(s)

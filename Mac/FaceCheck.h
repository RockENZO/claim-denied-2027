#pragma once
// --acting [seconds]: full figures close to a lens through one scripted knock, as the replay camera would see them.
// Saves each performer from the front, three quarters and the side, on the ground and in the air.
static int actingCheck(){
    assert(!saveEnabled);closeUp=1;
    auto studio=[SCNScene scene];auto stage=studio.rootNode;studio.background.contents=rgb(0x5d6a78);
    auto key=node(stage,nil,{-2,4,-3},0);key.light=[SCNLight light];key.light.type=SCNLightTypeDirectional;key.light.intensity=1000;key.light.color=rgb(0xfff0dc);[key lookAt:xyz({0,1,1.2})];
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=520;
    auto lens=node(stage,nil,{},0);lens.camera=[SCNCamera camera];lens.camera.zNear=.03;lens.camera.fieldOfView=20;
    auto r=[SCNRenderer rendererWithDevice:nil options:nil];r.scene=studio;r.pointOfView=lens;
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/acting" withIntermediateDirectories:YES attributes:nil error:nil];
    for(int who=0;who<4;who++){
        life.cast=who;wardrobe();auto subject=node(stage,nil,{},0);
        for(int i=0;i<=156;i++)@autoreleasepool{
            double t=i/60.;float strain=i<18?.05f:i<48?.05f+.44f*(i-18)/30.f:i<88?1.f:.04f;
            life.injury=i<48?0:i<100?40:78;
            Game g;g.phase=Game::Fall;g.stature=life.performer().stature();g.side={1,0,0};g.time=t;extra.limp=0;
            const bool falling=i>=60&&i<120;double k=falling?std::sin((i-60)/60.*M_PI):0,size=g.stature;
            V hip={0,.93*size+.5*k,1.2};g.body[0]=hip;g.body[1]=hip+V{.10*k,.52,.04-.12*k}*size;g.body[2]=g.body[1]+V{.05*k,.26,.02}*size;
            for(int s=0;s<2;s++){double x=s?1:-1;g.body[3+2*s]=g.body[1]+V{x*(.24+.10*k),-.24+.3*k,-.02}*size;g.body[4+2*s]=g.body[1]+V{x*(.27+.28*k),-.48+.62*k,-.12}*size;
                g.body[7+2*s]=hip+V{x*(.10+.05*k),-.42+.1*k,-.05-.2*k}*size;g.body[8+2*s]=hip+V{x*(.11+.08*k),-.84+.15*k,.02+.12*k}*size;}
            animateRunner(g,subject,fabric,nullptr,strain);extra.limp=-1;
            if(i!=6&&i!=46&&i!=54&&i!=66&&i!=84&&i!=130&&i!=156)continue;
            F3 head=rig[17].simdPosition+simd_act(rig[17].simdOrientation,(restPos[17]+F3{0,.09f,.05f})*float(size));
            for(int v=0;v<3;v++){
                float a=v*.72f;lens.simdPosition=head+F3{1.45f*std::sin(a),.03f,-1.45f*std::cos(a)};[lens lookAt:xyz({head.x,head.y,head.z})];
                auto pic=[r snapshotAtTime:t withSize:CGSizeMake(360,360) antialiasingMode:SCNAntialiasingModeMultisampling4X];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                if(![[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/acting/%d-%d-%03d.png",who,v,i] atomically:YES])return 1;
            }
        }
        [subject removeFromParentNode];
    }
    // What the working face costs a full figure, alternating with and without it.
    life.cast=0;life.injury=78;wardrobe();auto subject=node(stage,nil,{},0);double spent[2]={};int n=0;
    for(int i=0;i<480;i++)@autoreleasepool{
        closeUp=i/40&1;Game g;g.phase=Game::Fall;g.stature=1;g.side={1,0,0};g.time=i/60.;
        for(int j=0;j<11;j++)g.body[j]=pose[j]+V{0,0,.1*std::sin(i*.1)};
        double from=CACurrentMediaTime();animateRunner(g,subject,fabric,nullptr,.5f+.5f*std::sin(i*.2f));
        if(i%40>4){spent[closeUp]+=CACurrentMediaTime()-from;n++;}
    }
    printf("skin and face: %.2f ms with painted eyes, %.2f ms with a working face (CPU, offline)\n",spent[0]*2000/n,spent[1]*2000/n);
    return 0;
}
// --acting blood: a head held still in six attitudes, 78 points hurt. The blood has to run the way a plumb line hangs, stop short of
// the eyes, come out the same at 60 and 120 beats a second, and leave a still upright face exactly as the original draws it.
static int bloodCheck(){
    assert(!saveEnabled);closeUp=1;
    auto studio=[SCNScene scene];auto stage=studio.rootNode;studio.background.contents=rgb(0x5d6a78);
    auto key=node(stage,nil,{-2,4,-3},0);key.light=[SCNLight light];key.light.type=SCNLightTypeDirectional;key.light.intensity=1000;key.light.color=rgb(0xfff0dc);[key lookAt:xyz({0,1,1.2})];
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=520;
    auto board=[SCNBox boxWithWidth:6 height:.1 length:6 chamferRadius:0];
    auto deck=node(stage,board,{0,0,0},0x8d8a84);
    auto lens=node(stage,nil,{},0);lens.camera=[SCNCamera camera];lens.camera.zNear=.03;lens.camera.fieldOfView=22;
    auto r=[SCNRenderer rendererWithDevice:nil options:nil];r.scene=studio;r.pointOfView=lens;
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/blood" withIntermediateDirectories:YES attributes:nil error:nil];
    const struct{const char *name;F3 axis;float turn;}ways[]={{"upright",{0,0,1},0},{"left",{0,0,1},1.57f},{"right",{0,0,1},-1.57f},{"inverted",{0,0,1},3.14f},{"back",{1,0,0},1.4f},{"tipped",{0,0,1},2.4f}};
    int bad=0;
    for(int who=0;who<4;who++){
        life.cast=who;life.injury=78;wardrobe();
        for(auto &way:ways){
            simd_float2 ends[2]={};float lengths[2]={},agree=1;int stains=0;
            for(int fine=0;fine<2;fine++)@autoreleasepool{
                auto subject=node(stage,nil,{},0);subject.simdOrientation=simd_quaternion(way.turn,way.axis);const int rate=fine?120:60;
                Game g;g.stature=life.performer().stature();g.seat();
                for(int i=0;i<=rate*3;i++)@autoreleasepool{g.time=double(i)/rate;extra.limp=0;animateRunner(g,subject,fabric,nullptr,.3f);
                    if(!i){F3 h=leadOf(subject).headIn(subject);deck.position=xyz({h.x,h.y-.45,h.z});[SCNTransaction flush];}}
                extra.limp=-1;auto &l=leadOf(subject);auto &p=l.parts;
                if(!p.runs.empty()){auto &at=p.runs.front().at;ends[fine]=at.back();for(size_t k=1;k<at.size();k++)lengths[fine]+=simd_distance(at[k],at[k-1]);
                    F3 low=p.pull;simd_float2 went=at.back()-at.front(),want={low.x,low.y};if(simd_length(want)>.3f&&simd_length(went)>.004f)agree=simd_dot(simd_normalize(went),simd_normalize(want));
                    for(auto &q:at)bad+=Head::inEye(features[independent(who)?who:0],q.x,q.y)>0;}
                stains=int(p.stains.size());
                if(fine){
                    F3 head=l.headIn(subject),front=l.facing(subject);lens.simdPosition=head+front*1.0f;[lens lookAt:xyz({head.x,head.y,head.z}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                    auto save=[&](const char *kind){auto pic=[r snapshotAtTime:0 withSize:CGSizeMake(480,480) antialiasingMode:SCNAntialiasingModeMultisampling4X];auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                        [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/blood/%d-%s%s.png",who,way.name,kind] atomically:YES];};
                    save("");
                    if(stains){F3 s=p.stains.front().simdWorldPosition;lens.simdPosition=s+F3{.15f,.45f,-.35f};[lens lookAt:xyz({s.x,s.y,s.z})];save("-floor");}
                }
                p.wipe();[subject removeFromParentNode];
            }
            const bool still=!strcmp(way.name,"upright");const float apart=simd_distance(ends[0],ends[1])*1000;
            printf("%d %-8s ran %.1f and %.1f mm, %.2f along the plumb line, 60 and 120 Hz end %.1f mm apart, %d on the floor\n",who,way.name,lengths[0]*1000,lengths[1]*1000,agree,apart,stains);
            bad+=still?lengths[1]>0:agree<.5f;bad+=apart>4;bad+=!stains;
        }
    }
    printf("blood: %d wrong\n",bad);return bad?1:0;
}
// How much of the face is behind something of the set, from where the lens really is: 37 lines to a disc over the features.
static float hidden(SCNNode *world,SCNNode *lens,const Lead &l,SCNNode *who,bool low){
    const F3 eye=lens.simdWorldPosition,up=simd_normalize(simd_mul(who.simdWorldTransform,simd_make_float4(simd_act(l.turns[17],F3{0,1,0}),0)).xyz);
    const F3 mid=l.headIn(who)+up*.045f,z=simd_normalize(eye-mid),x=simd_normalize(simd_cross(F3{0,1,0},z)),y=simd_cross(z,x);int lost=0,n=0;
    for(int ring=0;ring<4;ring++)for(int k=0;k<std::max(1,ring*6);k++){
        const float a=k*float(M_PI)/(3*std::max(1,ring)),r=ring*.026f;F3 to=mid+z*.085f+(x*std::cos(a)+y*std::sin(a))*r,from=eye+simd_normalize(to-eye)*.08f;   // nearer than that is not drawn
        if(low&&to.y<eye.y-.12f)continue;                // the ground it lies on
        n++;
        for(SCNHitTestResult *hit in [world hitTestWithSegmentFromPoint:SCNVector3Make(from.x,from.y,from.z) toPoint:SCNVector3Make(to.x,to.y,to.z)
            options:@{SCNHitTestBackFaceCullingKey:@NO,SCNHitTestOptionSearchMode:@(SCNHitTestSearchModeAll),SCNHitTestOptionCategoryBitMask:@(Head::setBits)}])if(hit.node.opacity>.5){lost++;break;}
    }
    return n?float(lost)/n:0;
}
// --cutaway [event [seconds before the performer lets go]]: plays a short take of each event, replays it, and saves what the replay cuts to.
static int cutawayCheck(Play *view,const char *only,double leave){
    assert(!saveEnabled);Booth::level=0;motion.enabled=true;
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/cutaway" withIntermediateDirectories:YES attributes:nil error:nil];
    const struct{int key;const char *name;double out;}takes[]={{18,"roof",2.6},{20,"canyon",9},{21,"yard",9},{23,"street",4},{22,"arena",3},{26,"golf",5}};
    Career fresh=life;fresh.cash=90000;int total=0;   // solvent, so a hard landing is only a hard landing
    setvbuf(stdout,nullptr,_IOLBF,0);
    for(auto &k:takes)@autoreleasepool{
        if(only&&strcmp(only,k.name))continue;
        life=fresh;Lead::tender=!getenv("CLAIMS_PLAIN");for(auto &l:leads)l->knocks=0;memset(keys,0,sizeof keys);[view selectEvent:k.key];motion.reveal=0;Booth::slate=4;
        auto over=[&]{return golf?roundGolf.phase==Golf::Done:bumper?matchCars.phase==Bumper::Done:street?tow.phase==Tow::Done:outdoors?hill.state==Canyon::Done:match.done(game);};
        [view action:49];
        if(k.key==21){for(int i=0;i<80;i++)[view simulate:dt];[view releaseKey:49];}
        keys[13]=!outdoors;bool left=false;int n=0;
        for(;n<120*90&&!over()&&!life.unconscious();n+=4)@autoreleasepool{
            if(!left&&n*dt>(leave>0?leave:k.out)&&!outdoors){left=true;[view action:k.key==18?49:14];keys[14]=keys[49]=false;}
            [view simulate:4*dt];
        }
        if(!over()||Cutaway::on)printf("%s: over %d after %.1f s, cut %d\n",k.name,over(),n*dt,Cutaway::on);
        // CLAIMS_PLAIN=1 leaves the small knocks out, for comparison.
        assert(over()&&!Cutaway::on);life=fresh;life.injury=getenv("CLAIMS_HURT")?atof(getenv("CLAIMS_HURT")):45;for(auto &mark:streetTape.marks)mark.startInjury=int(life.injury);int felt=0;for(auto &l:leads)if(l->target&&!l->guest)felt=std::max(felt,l->knocks);
        printf("%s: %d knocks showed on the face\n",k.name,felt);
        for(auto &l:leads)l->knocks=0;
        SCNNode *lens=view.pointOfView;[SCNTransaction flush];
        const double near=lens.camera.zNear;const auto balance=life.cash;
        int before=Cutaway::shots,lowBefore=Cutaway::lows,held=0,frames=0;std::string lengths;double worst=0,sum=0;int veiled=0,buried=0,seen=0,marks=0,spotted=0;float most=0;
        [view action:35];keys[35]=false;assert(replay);
        while(replay&&frames<40000)@autoreleasepool{
            double from=CACurrentMediaTime();[view simulate:2*dt];double ms=(CACurrentMediaTime()-from)*1e3;
            frames++;sum+=ms;worst=std::max(worst,ms);
            // The set is wiped for the next take as soon as this is over, so look at the blood while it runs.
            for(auto &l:leads)if(l->target&&!l->guest&&!l->parts.stains.empty()){
                const int lying=int(l->parts.stains.size());if(lying>marks){marks=lying;spotted=0;}
                if(Cutaway::on||++spotted!=10)continue;
                // Standing over the latest of them; the last picture taken is the one that stays.
                const F3 s=l->parts.stains.back().simdWorldPosition;const auto was=lens.simdWorldTransform;const double wide=lens.camera.fieldOfView,close=lens.camera.zNear;
                lens.simdWorldPosition=s+F3{.45f,1.25f,.6f};lens.camera.fieldOfView=34;lens.camera.zNear=.05;[lens lookAt:xyz({s.x,s.y,s.z}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                view.hud.alphaValue=0;[SCNTransaction flush];(void)view.snapshot;auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];view.hud.alphaValue=1;
                [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}]writeToFile:[NSString stringWithFormat:@".build/cutaway/%s-floor.jpg",k.name] atomically:YES];
                lens.simdWorldTransform=was;lens.camera.fieldOfView=wide;lens.camera.zNear=close;
            }
            if(!Cutaway::on){if(held){lengths+=" "+std::to_string(held*17);assert(held*17>=500);}held=0;continue;}   // never a flash
            assert(replay&&lens.camera.zNear<.1);
            for(auto &l:leads)if(l->filmed&&l->target){const float part=hidden(view.scene.rootNode,lens,*l,l->target,Cutaway::low);seen++;veiled+=part>.2f;buried+=part>.5f;most=std::max(most,part);if(getenv("CLAIMS_VEIL"))printf("  shot %d frame %d: %.0f%% hidden\n",Cutaway::shots-before,held+1,part*100);}
            if(++held==4||held==24||held==44){
                [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
                pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}]writeToFile:[NSString stringWithFormat:@".build/cutaway/%s-%d-%02d.jpg",k.name,Cutaway::shots-before,held] atomically:YES])return 1;
            }
        }
        int again=0;for(auto &l:leads)if(l->target&&!l->guest)again=std::max(again,l->knocks);
        printf("%s: %d knocks in the replay, %d drops on the ground\n",k.name,again,marks);
        printf("%s: of %d frames on a face, %d have over a fifth of it behind the set and %d over half, worst %.0f%%\n",k.name,seen,veiled,buried,most*100);
        assert(!replay&&!Cutaway::on&&std::abs(lens.camera.zNear-near)<1e-6&&life.cash==balance);
        printf("%s: take %.1f s, %d face shots, %d from the ground (ms:%s), replay step mean %.2f worst %.2f ms\n",k.name,n*dt,Cutaway::shots-before,Cutaway::lows-lowBefore,lengths.c_str(),sum/std::max(1,frames),worst);total+=Cutaway::shots-before;
    }
    printf("%d face shots; every lens restored\n",total);return 0;
}

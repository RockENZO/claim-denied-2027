// A continuous street with four independently accessible lots.
static SCNScene *neighborhood;
static SCNNode *localCamera,*resident,*ride,*panorama,*townSun,*footShadow;
static NSArray *places=@[@"Mercy Hospital",@"Repo Motors",@"Sunset Flats",@"The Hills Villa"];
static NSArray *benefits=@[@"Clear all injuries",@"Own a sedan   /   drive anywhere on this road",
                           @"Recover 6 per take for 6 takes",@"Recover 12 per take forever. Replaces rental."];
static int colors[]={0xae1733,0xc86b20,0x196663,0x403058};
static void makeTown(){
    neighborhood=[SCNScene scene];auto stage=neighborhood.rootNode;
    localCamera=node(stage,nil,{},0);localCamera.camera=showLens();localCamera.camera.zFar=190;
    panorama=[sky clone];[stage addChildNode:panorama];
    neighborhood.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;
    neighborhood.fogColor=rgb(0xd8c5ae);neighborhood.fogStartDistance=40;neighborhood.fogEndDistance=120;
    townSun=[keyLight clone];[stage addChildNode:townSun];
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=690;
    auto square=node(stage,nil,{},0);
    auto road=node(stage,[SCNPlane planeWithWidth:11 height:202],{0,0,-75},white);
    road.eulerAngles=xyz({-M_PI_2,0,0});
    auto asphalt=[SCNMaterial material];
    repeatMap(asphalt.diffuse,surface(@"asphalt_02_diff_1k"),2,37);
    repeatMap(asphalt.normal,surface(@"asphalt_02_nor_gl_1k"),2,37);
    road.geometry.firstMaterial=asphalt;
    auto tree=[SCNNode node];
    prop(tree,@"Tree0",skin(@"tree_small_02_branch_diff_1k"));
    prop(tree,@"Tree1",skin(@"tree_small_02_leaves_diff_1k",nil,@"tree_small_02_opacity"));
    prop(tree,@"Tree2",skin(@"tree_small_02_diff_1k"));
    for(int side:{-1,1}){
        auto curb=box(square,{side*16.,-.04,-75},{21,.2,202},white);
        curb.geometry.firstMaterial=cement(10,82,0xdddad0);
        box(square,{side*5.3,.008,-75},{.1,.01,202},paper);
        for(int j=0;j<47;j++)box(square,{side*.085,.008,14.-j*4},{.07,.01,2.5},0xf5cb66);
        for(int j=-1;j<10;j++){
            double z=-14.-18*j;
            bool poi=j>=0&&j<=6&&j%2==0&&side==(j%4?1:-1);
            if(!poi&&j>=0&&j%3==0){
                bungalow(stage,{side*17.3,.065,z},-side*M_PI_2,j);
                box(square,{side*13.,.086,z},{7.,.06,1.55},0xc5bdb2);
                continue;
            }
            int i=poi?j/2:0;
            double height=poi?(i==0?13:i==1?4:i==2?17:6.6):5+(j+3)*7%10;
            auto block=node(square,nil,{side*12.,0,z},0);
            auto wall=box(block,{side*5.,height*.5,0},{10,height,15},white);
            wall.geometry.firstMaterial=cement(4,height/2,poi?0xfff6e2:0xaca49a);
            if(!poi&&j%2)repeatMap(wall.geometry.firstMaterial.diffuse,surface(@"Brick"),5,height/3);
            for(int f=0;f*3+2<height;f++){
                for(int k=-2;k<=2;k++){
                    box(block,{0,1.59+3*f,k*2.86},{.14,2.24,2.48},(j+k+f)%9?0x304454:0xb3875e);
                    box(block,{0,1.59+3*f,k*2.86},{.19,2.24,.065},0x777674);
                }
                box(block,{0,3.04+3*f,0},{poi&&i==3?3.:.72,.23,15.5},0xc2b8ad);
            }
            if(poi){
                box(block,{-side*.9,3.13,0},{2.2,.38,13.2},colors[i]);
                for(double dz:{-5.6,5.6})box(block,{-side*.94,1.5,dz},{.18,3,.18},paper);
                auto sign=[NSImage imageWithSize:NSMakeSize(768,144) flipped:YES drawingHandler:^BOOL(NSRect rect){
                    panel(0,0,768,144,colors[i]);
                    type([places[i] uppercaseString],384,21,76,paper,.5,@"Impact",false,711);
                    return YES;
                }];
                auto board=node(block,[SCNPlane planeWithWidth:7.68 height:1.44],{-side*2.04,3.59,0},white);
                board.geometry.firstMaterial.diffuse.contents=sign;
                board.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;
                board.eulerAngles=xyz({0,-side*M_PI_2,0});
                if(i==0){
                    box(block,{0,6,0},{.5,3,.94},redInk);
                    box(block,{0,6,0},{.51,.94,3},redInk);
                }
                if(i==1)for(int k:{-1,1}){
                    auto showroom=motor(stage,k>0?Wagon:SedanA,k>0?0xa32215:0x184275);
                    showroom.position=xyz({9,.06,z+3.*k});showroom.eulerAngles=xyz({0,-.6,0});
                }
                if(i==3){
                    for(int j=-5;j<=5;j++)box(block,{-side*1.34,3.76,1.35*j},{.055,1.06,.055},0x473528);
                    box(block,{-side*1.34,4.31,0},{.1,.09,14.5},0x473528);
                    for(double dz:{-6.,6.}){
                        box(block,{-side*2.,.39,dz},{1.2,.74,2.8},0xe4dcc7);
                        oval(block,{-side*2.,.97,dz},{.6,.5,1.32},0x496333);
                    }
                    box(block,{side*4.,6.65,0},{11,.3,16},0x514136);
                    for(double dz:{-6.,6.})box(block,{-side*.96,4.8,dz},{.4,3.6,.4},paper);
                }
            }
            auto t=[tree clone];[stage addChildNode:t];t.position=xyz({side*11.55,.03,z+8});
            t.eulerAngles=xyz({0,2.34*j,0});double s=.81+.21*cos(j);t.scale=xyz({s,s,s});
        }
    }
    for(int i=0;i<4;i++)for(int k=-5;k<=5;k++)
        box(square,{k*.92,.01,-Career::blocks[i]-4},{.48,.009,2.6},0xd3d1c5);
    [stage addChildNode:square.flattenedClone];[square removeFromParentNode];
    resident=node(stage,nil,{},0);
    footShadow=oval(stage,{}, {.4,.006,.32},blackInk);footShadow.opacity=.28;
    ride=motor(stage,SedanB,0x255289,true);
}
static void syncTown(){
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    auto &d=district;
    V p={d.x,std::abs(d.x)>5.5?.06:0.,-d.distance};
    resident.hidden=footShadow.hidden=d.driving;ride.hidden=!d.driving;
    if(d.driving){
        ride.position=xyz(p);ride.eulerAngles=xyz({0,d.heading,0});
        spinWheels(ride,d.travel/trim(SedanB).radius);
    }else{
        Game walker;walker.phase=Game::Fall;
        double swing=sin(d.travel*2.75);
        for(int i=0;i<11;i++)walker.body[i]=pose[i]-V{0,0,1.26};
        walker.body[1]={0,1.31,-.025};walker.body[2]={0,1.57,-.04};
        for(int s=0;s<2;s++){
            double sign=s?1:-1,step=sign*swing;
            walker.body[3+2*s]={sign*.245,1.12,-.12*step};
            walker.body[4+2*s]={sign*.245,.88,-.22*step-.1};
            walker.body[7+2*s]={sign*.12,.51,.14*step-.09};
            walker.body[8+2*s]={sign*.13,.15+.12*std::max(0.,sign*cos(d.travel*2.75)),.32*step};
        }
        walker.stature=life.performer().stature();
        for(auto &q:walker.body)q=q*walker.stature;
        animateRunner(walker,resident,fabric);
        resident.position=xyz(p);resident.eulerAngles=xyz({0,d.heading,0});
        footShadow.position=xyz(p+V{0,.023,0});
    }
    V eye={p.x*.57,d.driving?5.8:3.45,p.z+(d.driving?10.5:6.7)};
    localCamera.position=xyz(eye);localCamera.camera.fieldOfView=55;
    [localCamera lookAt:xyz({p.x*.86,1,p.z-3.1})];
    int location=d.nearby();
    if(confirmBuy&&location>=0){
        double side=location%2?1:-1,z=-Career::blocks[location];
        eye={side*1.2,2.3,z+5.6};
        localCamera.position=xyz(eye);
        [localCamera lookAt:xyz({side*11,3.4,z}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    }
    townSun.position=xyz(p+V{-12,12,-7});panorama.position=xyz(eye);
    [SCNTransaction commit];
}
static void jobBoard(){
    static NSArray *shows=@[@"Rooftop checkout",@"Rooftop duel",@"Downhill deductible",@"Air mail",@"Rush hour"];
    static NSArray *tasks=@[@"Bail out and hit 5 boxes",@"Beat Ed in one round",@"Finish through at least 1 gold gate",
                            @"Reach 3 addresses, one by trampoline",@"Finish with 10 of 13 jumps"];
    overlay(0,0,1280,720,blackInk,.78);
    cut(83,68,602,90,paper);type(@"SPONSOR BOARD",114,72,68,blackInk,0,@"Impact",false);
    type(wallet(),1175,105,24,paper,1);
    type(@"One fee per performer. Hospital bills not included.",102,180,23);
    for(int i=0;i<Career::JobCount;i++){
        int y=243+66*i;bool done=life.completed&(1<<i),paid=life.paid&(1<<i);
        cut(88,y,1100,57,done&&!paid?0x236046:blackInk);
        type(shows[i],112,y+12,24);
        type(tasks[i],423,y+13,22);
        type(paid?@"PAID":[NSString stringWithFormat:@"%@    $%d",done?@"READY":@"OPEN",Career::fees[i]],1159,y+13,22,done?lime:paper,1);
    }
    if(life.ready())prompt([NSString stringWithFormat:@"collect $%d",life.ready()],padUI?@"A":@"SPACE",611,1174);
    else type(life.paid==31?@"Every sponsor paid. Try living.":@"No outstanding payments.",1174,613,23,paper,1);
    prompt(@"back",padUI?@"B":@"ESC",611,254);
}
static void drawTown(){
    if(jobs){jobBoard();return;}
    cut(25,22,1230,67,blackInk);type([NSString stringWithFormat:@"%@    /    %@",wallet(),fans()],52,38,26,paper,0,@"HelveticaNeue-Bold",true,720);
    cut(25,89,1230,28,blackInk);type(profile(),52,92,18,paper);
    NSString *housing=life.home?@"villa":life.lease?[NSString stringWithFormat:@"rent  %d takes",life.lease]:@"no lease";
    type([NSString stringWithFormat:@"%@    /    %@    /    care $%d",life.car?@"sedan":@"on foot",housing,life.cost()],1224,39,24,paper,1);
    int near=district.nearby();
    for(int i=0;i<4;i++){
        double y=120+47*i,delta=Career::blocks[i]-district.distance;
        cut(36,y,334,43,i==near?colors[i]:blackInk);
        type(places[i],55,y+7,21);
        type(i==near?@"HERE":[NSString stringWithFormat:@"%@ %.0fm",delta>0?@"↑":@"↓",std::abs(delta)],349,y+7,20,white,1);
    }
    if(near>=0){
        auto p=Career::Place(near);
        cut(36,489,567,181,blackInk);
        type(places[near],64,506,33);
        type(life.owned(p)?(near==0?@"No injuries. A clerical miracle.":@"Already covered."):benefits[near],64,554,21);
        if(!life.owned(p)){
            type([NSString stringWithFormat:@"%@   $%d",confirmBuy?@"Confirm payment":@"Price",life.price(p)],64,604,26,0xffcc64);
            prompt(confirmBuy?@"pay":@"review",padUI?@"A":@"SPACE",602,572);
        }
    }
    if(notice)type(notice,638,326,26,paper,.5);
    if(!confirmBuy)prompt(life.ready()?[NSString stringWithFormat:@"sponsor +$%d",life.ready()]:@"sponsor board",padUI?@"Y":@"P",495);
    if(!confirmBuy&&life.car)prompt(district.driving?@"walk":@"call sedan",padUI?@"X":@"R",541);
    if(!confirmBuy)prompt(district.driving?@"drive":@"walk",padUI?@"LS":@"WASD",587);
    prompt(confirmBuy?@"cancel":resumeDuel?@"duel":@"events",padUI?@"B":@"ESC",633);
}
static void townAction(int k){
    if(jobs){
        if(k==53||k==35||k==48)jobs=false;
        if((k==49||k==36)&&life.collect())saveLife();
        return;
    }
    if(k==35&&!confirmBuy){jobs=true;district.speed=0;return;}
    if(k==53||k==48){
        if(confirmBuy){confirmBuy=false;syncTown();return;}
        town=false;menu=true;return;
    }
    if(k==15&&life.car&&!confirmBuy){
        district.driving=!district.driving;district.speed=0;district.heading=0;
        district.x=std::clamp(district.x,-3.6,3.6);syncTown();return;
    }
    if(k!=49&&k!=36)return;
    int near=district.nearby();if(near<0)return;
    auto p=Career::Place(near);if(life.owned(p))return;
    if(!confirmBuy){confirmBuy=true;notice=nil;syncTown();return;}
    confirmBuy=false;district.speed=0;syncTown();
    if(life.buy(p)){
        saveLife();
        notice=@[Booth::text(Booth::Care),@"Keys are yours. Try the brakes.",@"Six takes. No drums.",Booth::text(Booth::Villa)][near];
        if(p==Career::Villa||p==Career::Hospital)Booth::say(p==Career::Villa?Booth::Villa:Booth::Care);
    }else notice=@"Not enough after reserving hospital costs.";
}

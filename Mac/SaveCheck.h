#pragma once
// --saves: writes records in one process, kills it, and reads them back in the next.
// Uses a scratch preferences domain. The player's own domain is compared before and after.
static const int sample[]={1234,2345,3456,4567,5678,6789,7890};   // Sheet::Event order
static void expectRecords(std::array<int,Sheet::EventCount> want){
    for(int i=0;i<Sheet::EventCount;i++)if(Sheet::records[i]!=want[i]){
        printf("%s: read %d, expected %d\n",Sheet::page(i).record,Sheet::records[i],want[i]);abort();
    }
}
static int saveStep(NSString *step){
    loadSaves();saveEnabled=true;
    using namespace Sheet;
    std::array<int,EventCount> all{};std::copy_n(sample,int(EventCount),all.begin());
    if([step isEqual:@"write"]){
        expectRecords({});assert(Booth::level==2&&!calm&&!life.cash&&life.salt);
        assert(life.plan.hour()==9&&life.plan.day()==1&&life.plan.calling()&&life.plan.fee==600);   // first launch: a call straight away
        for(int i=0;i<EventCount;i++){assert(submit(Event(i),sample[i])==sample[i]&&fresh[i]);}
        kill(getpid(),SIGKILL);   // no goodbye, as in a crash or a force quit
    }
    if([step isEqual:@"beat"]){
        expectRecords(all);
        for(int i=0;i<EventCount;i++){submit(Event(i),sample[i]-1);assert(!fresh[i]);submit(Event(i),sample[i]);assert(!fresh[i]);}
        expectRecords(all);
        submit(VersusEd,8000);assert(fresh[VersusEd]&&!fresh[Checkout]);
        Booth::volume();toggleMotion();
        life.cash=5000;life.salt=721;life.cast=4;life.settle(1800,9,4,Career::Descent);saveLife();return 0;
    }
    all[VersusEd]=8000;
    if([step isEqual:@"recast"]){
        expectRecords(all);assert(Booth::level==0&&calm&&life.cast==4&&life.takes==1&&life.completed==1<<Career::Descent);
        life.cash=0;life.injury=79;assert(life.bankrupt());life.wake();saveLife();return 0;
    }
    if([step isEqual:@"after"]){
        expectRecords(all);assert(life.cast==5&&life.salt==721&&!life.cash&&!life.takes&&!life.completed);return 0;
    }
    // Saves as each earlier release left them.
    if([step isEqual:@"roof"]){expectRecords({900});submit(VersusEd,1500);expectRecords({900,0,0,0,0,0,1500});return 0;}
    if([step isEqual:@"three"]){expectRecords({900,800,700});assert(!life.cash);return 0;}
    if([step isEqual:@"district"]){
        expectRecords({900,800,700,600});
        assert(life.cash==43210&&life.injury==35&&life.lease==4&&life.cast==2&&life.takes==11&&life.car&&!life.home);
        assert(life.salt&&!life.completed&&!life.paid&&!life.hype&&!life.coma&&life.rescueOk&&savedRoom<0);
        // No clock in the file: eleven takes at three hours each, a call for now, and nothing charged for it.
        assert(life.plan.clock==35&&life.plan.calling()&&!life.plan.moved&&!life.rested);
        saveLife();return 0;
    }
    if([step isEqual:@"upgraded"]){   // the district save again, after this version rewrote it
        assert(life.plan.clock==35&&life.plan.calling()&&life.plan.booked==1);
        // Miss it once in bed, then stop dead.
        life.rest();life.sleep();assert(life.plan.moved==1&&life.rested&&life.injury<35&&life.lease==4);saveLife();
        [prefs setObject:@[@(life.plan.clock),@(life.plan.event),@(life.plan.slot),@(life.plan.fee),@(life.injury)] forKey:@"expected"];
        expectRecords({900,800,700,600});assert(life.cash==43210&&life.lease==4&&life.takes==11&&life.car&&life.salt);
        [prefs synchronize];kill(getpid(),SIGKILL);
    }
    if([step isEqual:@"slept"]){
        NSArray *was=[prefs arrayForKey:@"expected"];auto &p=life.plan;
        assert(p.clock==[was[0] intValue]&&p.event==[was[1] intValue]&&p.slot==[was[2] intValue]&&p.fee==[was[3] intValue]&&p.moved==1&&p.booked==1);
        assert(life.rested&&!life.rest()&&life.injury==[was[4] intValue]&&life.lease==4&&p.miss.event<0);
        return 0;
    }
    if([step isEqual:@"torn"]){   // a call sheet nobody could have written
        assert(life.plan.clock==2+3*7&&life.plan.calling()&&life.plan.fee>=600&&!life.plan.moved&&life.cash==10);return 0;
    }
    if([step isEqual:@"stale"]){   // an older version played on and left yesterday's call behind
        assert(life.plan.clock==500&&life.plan.calling()&&!life.plan.moved);return 0;
    }
    if([step isEqual:@"economy"]){
        expectRecords({900,800,700,600});
        assert(Booth::level==1&&calm&&life.coma&&life.rescueOk&&!life.forcedRestart&&life.rescues==2&&life.home&&life.hype==480.5&&life.completed==13&&life.paid==5);
        return 0;
    }
    if([step isEqual:@"damaged"]){
        expectRecords({1200,0,topRecord,0,0,0,0});assert(Booth::level==2);
        submit(Downhill,50);expectRecords({1200,50,topRecord,0,0,0,0});return 0;
    }
    return 2;
}
static int saveCheck(const char *step,const char *domain){
    if(step){
        assert(domain&&strstr(domain,".check-"));
        prefs=[[NSUserDefaults alloc] initWithSuiteName:@(domain)];return saveStep(@(step));
    }
    auto own=NSUserDefaults.standardUserDefaults;
    NSString *player=NSBundle.mainBundle.bundleIdentifier;
    NSDictionary *before=[own persistentDomainForName:player];
    NSString *scratch=[NSString stringWithFormat:@"%@.check-%d",player,getpid()];
    int failed=0,launches=0;
    auto launch=[&](NSString *name,bool killed=false){
        auto task=[NSTask new];task.executableURL=NSBundle.mainBundle.executableURL;task.arguments=@[@"--saves",name,scratch];
        if(![task launchAndReturnError:nil])abort();
        [task waitUntilExit];launches++;
        bool ok=killed?task.terminationReason==NSTaskTerminationReasonUncaughtSignal&&task.terminationStatus==SIGKILL:
            task.terminationReason==NSTaskTerminationReasonExit&&!task.terminationStatus;
        printf("  %-9s %s\n",name.UTF8String,ok?"ok":"FAILED");failed+=!ok;
    };
    auto start=[&](NSDictionary *saved){[own setPersistentDomain:saved forName:scratch];[own synchronize];};
    launch(@"write",true);launch(@"beat");launch(@"recast");launch(@"after");
    start(@{@"roofBest":@900});launch(@"roof");
    start(@{@"roofBest":@900,@"hillBest":@800,@"airBest":@700});launch(@"three");
    NSDictionary *four=@{@"roofBest":@900,@"hillBest":@800,@"airBest":@700,@"towBest":@600};
    NSMutableDictionary *d=[four mutableCopy];
    d[@"district.v1"]=@{@"cash":@43210,@"injury":@35,@"lease":@4,@"cast":@2,@"takes":@11,@"car":@YES,@"villa":@NO};
    start(d);launch(@"district");launch(@"upgraded",true);launch(@"slept");
    start(@{@"district.v1":@{@"cash":@10,@"takes":@7,@"clock":@"noon",@"callEvent":@99,@"callSlot":@[@3],@"callFee":@-5,@"callMoved":@8}});launch(@"torn");
    start(@{@"district.v1":@{@"cash":@10,@"takes":@9,@"clock":@500,@"callEvent":@2,@"callSlot":@11,@"callFee":@600,@"callMoved":@1}});launch(@"stale");
    d[@"commentary.level"]=@1;d[@"motion.reduced"]=@YES;
    d[@"district.v1"]=@{@"forcedRestart":@NO,@"coma":@YES,@"completed":@13,@"paid":@5,@"cash":@90000,@"injury":@100,@"lease":@0,@"cast":@6,
        @"takes":@40,@"car":@NO,@"villa":@YES,@"hype":@480.5,@"rescues":@2,@"rescueOk":@YES};
    start(d);launch(@"economy");
    start(@{@"roofBest":@"1200",@"hillBest":@-40,@"airBest":@(1LL<<40),@"towBest":@[@1],@"riotBest":@"none",@"commentary.level":@9,@"district.v1":@"lost"});
    launch(@"damaged");
    [own removePersistentDomainForName:scratch];[own synchronize];
    NSString *file=[NSHomeDirectory() stringByAppendingFormat:@"/Library/Preferences/%@.plist",scratch];
    [NSFileManager.defaultManager removeItemAtPath:file error:nil];
    NSDictionary *now=[own persistentDomainForName:player];
    bool untouched=now==before||[now isEqual:before];
    printf("Saves: %d launches, %d failed, player's own domain %s\n",launches,failed,untouched?"unchanged":"CHANGED");
    return failed||!untouched;
}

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
        saveLife();return 0;
    }
    if([step isEqual:@"upgraded"]){   // the district save again, after this version rewrote it
        expectRecords({900,800,700,600});assert(life.cash==43210&&life.lease==4&&life.takes==11&&life.car&&life.salt);return 0;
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
    start(d);launch(@"district");launch(@"upgraded");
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

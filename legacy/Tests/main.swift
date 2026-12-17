import Foundation
for stage in 0...2 {
    var wins = 0, misses = 0, tricks = 0
    for tick in 0..<252 {
        for control in [-1.0,0,1] {
            var f = Flight(stage:stage)
            for _ in 0..<tick { f.step(1/120,steer:0) }
            f.launch()
            for _ in 0..<300 { f.step(1/120,steer:control) }
            precondition(f.phase == .settled && f.y == 126)
            if f.landed {
                precondition(f.score >= 500)
                if control == 0 { wins += 1 }
                if f.flips > 0 { tricks += 1 }
            } else {
                precondition(f.score == 0)
                misses += 1
            }
        }
    }
    print(stage+1,wins,tricks,misses)
    precondition(min(wins,tricks,misses)>0)
}

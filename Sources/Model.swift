import Foundation

struct Flight {
    enum Phase { case ready, flying, settled }
    var phase = Phase.ready
    var stage = 0
    var t = 0.0, air = 0.0, x = 220.0, y = 199.0, vx = 0.0, vy = 0.0, angle = 0.0
    var power: Double { 0.5 - 0.5*cos(t*3) }
    var pad: Double { [825,942,852][stage] + [0,68,145][stage]*sin(t*[0,1.9,2.45][stage]) }
    var radius: Double { [100,83,70][stage] }
    var wind: Double { [0,-48,65][stage] }
    var miss: Double { abs(x-pad) }
    var landed: Bool { miss <= radius }
    var flips: Int { Int((abs(angle)+0.01)/(2 * Double.pi)) }
    var upright: Bool { cos(angle) > 0.84 }
    var score: Int { landed ? 500 + Int(500*(1-miss/radius)) + flips*250 + (upright ? 300 : 0) : 0 }
    mutating func launch() {
        guard phase == .ready else { return }
        vx = 295 + 260*power
        vy = 360 + 185*power
        phase = .flying
    }
    mutating func step(_ dt: Double, steer: Double) {
        if phase == .settled { return }
        t += dt
        guard phase == .flying else { return }
        air += dt
        vx += (wind+steer*160)*dt
        vy -= 765*dt
        x += vx*dt
        angle -= steer*6.8*dt
        y += vy*dt
        if y <= 126 {
            y = 126
            phase = .settled
        }
    }
}

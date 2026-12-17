import Cocoa
import SpriteKit

let ink = 0x112336, paper = 0xfff4cc, acid = 0xe1ff44, red = 0xff5031
func hue(_ hex: Int) -> NSColor {
    NSColor(srgbRed: Double(hex >> 16)/255, green: Double((hex >> 8)&255)/255,
            blue: Double(hex&255)/255, alpha: 1)
}
extension SKNode {
    @discardableResult func put<T: SKNode>(_ node:T, _ x:Double, _ y:Double) -> T {
        node.position = CGPoint(x:x,y:y)
        addChild(node)
        return node
    }
    @discardableResult func box(_ x:Double,_ y:Double,_ w:Double,_ h:Double,_ c:Int,_ r:Double = 0,_ line:Double = 0) -> SKShapeNode {
        let n = SKShapeNode(rectOf: CGSize(width:w,height:h),cornerRadius:r)
        n.fillColor = hue(c)
        n.strokeColor = hue(ink)
        n.lineWidth = line
        return put(n,x,y)
    }
    func poly(_ c:Int,_ coords:Double...) {
        let p = CGMutablePath()
        p.move(to: CGPoint(x:coords[0],y:coords[1]))
        for i in stride(from:2,to:coords.count,by:2) { p.addLine(to:CGPoint(x:coords[i],y:coords[i+1])) }
        p.closeSubpath()
        let n = SKShapeNode(path:p)
        n.fillColor = hue(c)
        n.lineWidth = 0
        addChild(n)
    }
    @discardableResult func label(_ s:String,_ x:Double,_ y:Double,_ size:Double,_ c:Int = paper,_ font:String = "AvenirNext-Heavy") -> SKLabelNode {
        let n = SKLabelNode(fontNamed:font)
        n.fontSize = size
        n.text = s
        n.fontColor = hue(c)
        n.verticalAlignmentMode = .center
        return put(n,x,y)
    }
}

final class Game: SKScene {
    var f = Flight()
    var keys = Set<UInt16>()
    var last = 0.0, accumulator = 0.0
    var rider = SKNode(), pad = SKNode(), gauge = SKNode(), shadow = SKNode()
    var prompt = SKLabelNode(), stats = SKLabelNode()
    var muted = false
    let defaults = UserDefaults.standard
    var bestKey: String { "best-\(f.stage)" }
    override func didMove(to view:SKView) { reset(0) }
    func reset(_ level:Int) {
        removeAllChildren()
        f = Flight(stage:level)
        last = 0
        accumulator = 0
        backgroundColor = hue([0xffad74,0x86d9d3,0xb595eb][level])
        // Sunset and cut-paper Adelaide foothills
        box(923,384,238,238,0xffeb99,119)
        for i in 0..<5 { box(923,305+Double(i)*15,244,9-Double(i),[0xffad74,0x86d9d3,0xb595eb][level]) }
        for (x,y) in [(75.0,397.0),(490,466),(1124,427)] {
            box(x,y,160,9,paper,5)
            box(x+28,y+9,74,10,paper,5)
        }
        poly(0xb66870,0,190,0,322,120,359,217,290,359,351,512,254,686,350,734,329,870,360,1060,276,1200,362,1200,190)
        poly(0x504967,0,135,0,264,156,307,313,234,446,289,655,231,808,293,935,245,1200,316,1200,135)
        let tower = put(SKNode(),697,155)
        tower.box(0,78,29,157,ink)
        tower.box(0,200,4,75,ink)
        tower.box(0,239,9,9,red,5)
        tower.poly(ink,-32,136,-46,175,46,175,32,136)
        for x in -2...2 { tower.box(Double(x*14),158,10,14,0x77c4bd) }
        tower.box(0,179,99,6,ink)
        for i in 0..<16 {
            let x = Double(i*80)
            box(x,174,80,Double(60+i*37%68),0x253750)
            for j in 0..<4 { box(x+Double(j*16)-24,192,10,6,(i+j)%3 == 0 ? 0xffbd77 : ink) }
        }
        box(600,122,1200,94,0x36485a)
        for i in 0..<15 { box(Double(i*90),146,44,4,0x96afae) }
        box(600,88,1200,24,ink)
        poly(ink,0,85,0,138,228,199,256,85)
        poly(acid,0,139,228,200,230,192,0,129)
        label("BAGGAGE   ↗",118,131,21).zRotation = 0.25
        pad = put(SKNode(),f.pad,100)
        pad.box(0,0,2*f.radius,46,red,11,5)
        pad.box(0,16,2*f.radius,12,acid,6,3)
        pad.label("DROP  HERE",0,-5,15)
        pad.label("▼",0,82,30,acid)
        shadow = box(f.x,104,85,10,ink,5)
        rider = put(SKNode(),f.x,f.y)
        for x in [-28.0,28] { rider.box(x,6,13,13,ink,7) }
        rider.box(0,22,85,30,red,8,4)
        for x in [-24.0,24] { rider.box(x,22,6,28,ink) }
        rider.box(-12,57,34,48,acid,11,4).zRotation = 0.28
        rider.box(11,42,54,16,ink,8).zRotation = 0.23
        rider.box(39,35,15,34,ink,7).zRotation = 0.35
        rider.box(49,23,26,12,paper,5,3)
        rider.box(-38,67,41,12,ink,6).zRotation = -0.42
        rider.box(-58,77,16,16,paper,8,3)
        rider.box(6,65,38,12,ink,6).zRotation = 0.37
        rider.box(27,73,15,15,paper,7,3)
        rider.box(-19,94,50,49,paper,23,4)
        rider.box(-8,94,36,17,ink,8)
        rider.box(-2,97,13,4,0x79ede5,2)
        rider.box(-28,106,7,20,red,3)
        for part in rider.children { part.position.y -= 55 }
        rider.position.y += 55
        // Broadcast graphics
        box(600,562,1200,76,ink)
        label("CLAIM",113,567,48,paper,"AvenirNext-HeavyItalic")
        label("DENIED",292,567,48,acid,"AvenirNext-HeavyItalic")
        label("2027",426,565,19,red)
        label("0\(level+1)    /    "+["CABIN BAGGAGE","HEADWIND","EXPRESS CHECK-IN"][level],699,563,22)
        label("BEST   "+String(format:"%04d",defaults.integer(forKey:bestKey)),1067,563,23,acid,"Menlo-Bold")
        box(600,38,1200,76,ink)
        label("POWER",67,41,16)
        box(222,41,210,16,0x425068,8)
        gauge = box(122,41,10,24,acid,4)
        prompt = label("SPACE   /   LAUNCH",570,41,25,acid)
        label("A  D   steer + flip     R   retry     1–3   stage     M   sound",967,41,15)
        stats = label("",600,492,19,ink,"Menlo-Bold")
        stats.text = ["ADL    •    GATE 01    /    NO WIND","←    HEADWIND    /    MOVING TARGET","TAILWIND    →    /    FAST TARGET"][level]
    }
    func sound(_ name:String) {
        if !muted { NSSound(named:name)?.play() }
    }
    override func keyDown(with event:NSEvent) {
        if event.isARepeat { return }
        keys.insert(event.keyCode)
        switch event.keyCode {
        case 18,19,20: reset(Int(event.keyCode)-18)
        case 15: reset(f.stage)
        case 46: muted.toggle()
        case 49:
            if f.phase == .settled { reset(f.landed ? (f.stage+1)%3 : f.stage) }
            else if f.phase == .ready {
                f.launch()
                sound("Pop")
                prompt.text = "A  /  D    AIR CONTROL"
            }
        default: break
        }
    }
    override func keyUp(with event:NSEvent) { keys.remove(event.keyCode) }
    override func update(_ time:TimeInterval) {
        if last == 0 { last = time }
        accumulator += min(0.05,time-last)
        last = time
        let steer = (keys.isDisjoint(with:[2,124]) ? 0.0 : 1.0) - (keys.isDisjoint(with:[0,123]) ? 0.0 : 1.0)
        let before = f.phase
        while accumulator >= 1.0/120 {
            f.step(1.0/120,steer:steer)
            accumulator -= 1.0/120
        }
        pad.position.x = f.pad
        if f.phase == .ready { gauge.position.x = 122+200*f.power }
        if before != .settled {
            rider.position = CGPoint(x:min(f.x,1140),y:f.y+55)
            rider.zRotation = f.angle
            shadow.position.x = rider.position.x
            if f.phase == .flying { stats.text = String(format:"AIR   %.2f s     /     FLIPS   %d",f.air,f.flips) }
            if f.phase == .settled { finish() }
        }
    }
    func finish() {
        sound(f.landed ? "Glass" : "Basso")
        if f.score > defaults.integer(forKey:bestKey) { defaults.set(f.score,forKey:bestKey) }
        rider.run(.group([.rotate(toAngle:f.landed && f.upright ? 0 : -1.5,duration:0.23,shortestUnitArc:true),
                          .sequence([.moveBy(x:0,y:40,duration:0.12),.moveBy(x:0,y:-40,duration:0.16)])]))
        for i in 0..<32 {
            let bit = box(rider.position.x,128,6,13,[red,acid,paper][i%3])
            let dx = Double.random(in:-130...130)
            let jump = Double.random(in:35...150)
            bit.run(.sequence([.group([.rotate(byAngle:6,duration:0.6),.sequence([.moveBy(x:dx/2,y:jump,duration:0.26),.moveBy(x:dx/2,y:-jump,duration:0.34)])]),.removeFromParent()]))
        }
        let card = put(SKNode(),600,367)
        card.box(0,0,624,186,ink,14)
        card.label(f.landed ? "DELIVERED!   +\(f.score)" : "CLAIM DENIED",0,41,47,f.landed ? acid : red,"AvenirNext-HeavyItalic")
        let joke = f.landed ? (f.upright ? "Your spine has been upgraded to business class." : "Bag arrived intact. Passenger sold separately.") : (f.x<f.pad ? "You missed your connecting floor. More power!" : "Welcome to Perth. Try less power.")
        card.label(joke,0,-10,20)
        card.label("OFFSET  \(Int(f.miss)) px    /    FLIPS  \(f.flips)    /    BEST  \(defaults.integer(forKey:bestKey))",0,-55,17,acid,"Menlo-Bold")
        card.zRotation = 0.035
        prompt.text = f.landed ? "SPACE   /   NEXT STAGE" : "SPACE   /   RETRY"
    }
}

let app = NSApplication.shared
app.setActivationPolicy(.regular)
let window = NSWindow(contentRect:NSRect(x:0,y:0,width:1200,height:600),styleMask:[.titled,.closable,.miniaturizable,.resizable],backing:.buffered,defer:false)
window.title = "Claim Denied 2027"
window.contentAspectRatio = NSSize(width:2,height:1)
window.contentMinSize = NSSize(width:760,height:380)
final class StageView: SKView {
    override var acceptsFirstResponder: Bool { true }
    override func keyDown(with event:NSEvent) {
        if event.modifierFlags.contains(.command) && event.charactersIgnoringModifiers == "q" {
            NSApp.terminate(nil)
        } else { scene?.keyDown(with:event) }
    }
    override func keyUp(with event:NSEvent) { scene?.keyUp(with:event) }
}
let view = StageView(frame:window.contentView!.bounds)
window.contentView = view
let game = Game(size:CGSize(width:1200,height:600))
game.scaleMode = .aspectFit
view.presentScene(game)
if CommandLine.arguments.contains("--preview") {
    game.reset(0)
    let texture = view.texture(from:game,crop:game.frame)!
    let data = NSBitmapImageRep(cgImage:texture.cgImage()).representation(using:.png,properties:[:])!
    try data.write(to:URL(fileURLWithPath:"Preview.png"))
    exit(0)
}
window.center()
window.makeKeyAndOrderFront(nil)
window.makeFirstResponder(view)
app.activate(ignoringOtherApps:true)
class Delegate: NSObject, NSApplicationDelegate {
    func applicationShouldTerminateAfterLastWindowClosed(_ sender:NSApplication) -> Bool { true }
    func applicationDidResignActive(_ notification: Notification) { game.keys.removeAll() }
}
let delegate = Delegate()
app.delegate = delegate
app.run()

// Street vehicles. Every car is a body, tinted glass, four turning wheels, plates, lamps and somebody at the wheel.
struct Trim {NSString *name;double radius,hub,front,rear;};
static const Trim& trim(int model){
    static const Trim table[]={{@"Pickup",.344,.731,-1.544,1.470},{@"SedanA",.339,.760,-1.454,1.401},{@"SedanB",.290,.697,-1.336,1.228},
        {@"Wagon",.295,.714,-1.418,1.296},{@"Hatch",.285,.668,-1.172,1.165},{@"Taxi",.311,.715,-1.408,1.321},{@"Van",.319,.807,-1.524,1.507}};
    return table[model];
}
// The red channel of the packed map marks paint. It travels in the emission slot and is cleared again.
// seams: door edges along the car (z), then the height they stop at. rust: 0 clean .. 1 neglected.
struct Seams {double side=9,front=0,middle=0,rear=0,top=0,rust=0;};
static SCNMaterial *coat(NSString *name,int paint,int band=-1,double low=0,double high=0,Seams door={}){
    auto m=skin([name stringByAppendingString:@"1"],nil);m.lightingModelName=SCNLightingModelPhysicallyBased;
    auto packed=surface([name stringByAppendingString:@"2"]);
    m.roughness.contents=packed;m.roughness.textureComponents=SCNColorMaskGreen;
    m.metalness.contents=packed;m.metalness.textureComponents=SCNColorMaskBlue;
    m.emission.contents=packed;m.doubleSided=YES;
    m.clearCoat.contents=@1;m.clearCoatRoughness.contents=@.06;
    // One text for every car, with its own colours and door lines handed over as numbers. Written into the text, they gave each
    // car a shader to itself, and the first time one drove into the picture the game stopped while it was being built.
    m.shaderModifiers=@{SCNShaderModifierEntryPointSurface:
        @"#pragma arguments\n"
        "float4 belt;\nfloat4 coatTone;\nfloat4 bandTone;\nfloat4 doorLines;\nfloat4 flanks;\n"
        "#pragma body\n"
        "float3 at=(scn_node.inverseModelViewTransform*float4(_surface.position,1.)).xyz;\n"
        "float paint=smoothstep(.2,.8,_surface.emission.r);_surface.emission=float4(0.);\n"
        "float two=bandTone.w*smoothstep(belt.x,belt.y,at.y)*(1.-smoothstep(belt.z,belt.w,at.y));\n"
        "float blot=sin(at.x*5.1+at.z*3.7)*sin(at.z*7.3-at.y*6.1)*sin(at.y*11.+at.x*8.3)*.5+.5;\n"
        "float3 tone=mix(coatTone.rgb,bandTone.rgb,two)*_surface.diffuse.rgb*(.93+.11*blot);\n"
        "_surface.diffuse.rgb=mix(_surface.diffuse.rgb,tone,paint);\n"
        "float flank=step(flanks.x,abs(at.x))*step(.30,at.y)*step(at.y,flanks.y);\n"
        "float gap=min(abs(at.z-doorLines.x),min(abs(at.z-doorLines.y),abs(at.z-doorLines.z)));\n"
        "float sill=abs(at.y-.31)+step(at.z,doorLines.x)+step(doorLines.z,at.z)+step(abs(at.x),flanks.x);\n"
        "float seam=max(flank*(1.-smoothstep(.004,.010,gap)),1.-smoothstep(.004,.010,sill));\n"
        "float flake=sin(at.x*61.+at.z*43.)*sin(at.z*77.-at.y*53.)*.5+.5;\n"
        "float rot=coatTone.w*paint*smoothstep(.60,.30,at.y)*smoothstep(.62,.86,blot*.75+flake*.4);\n"
        "_surface.diffuse.rgb=mix(_surface.diffuse.rgb,float3(.17,.062,.022)*(.7+.6*flake),rot);_surface.diffuse.rgb*=1.-.82*seam*paint;\n"
        "float dirt=smoothstep(.62,.18,at.y)*(.35+.55*blot);\n"
        "_surface.diffuse.rgb=mix(_surface.diffuse.rgb,float3(.115,.092,.068),dirt*.62);\n"
        "_surface.roughness=mix(_surface.roughness,.88,max(dirt*.8,rot));_surface.clearCoat=paint*(1.-max(dirt,rot));\n"};
    auto give=[&](NSString *key,double a,double b,double c,double d){[m setValue:[NSValue valueWithSCNVector4:SCNVector4Make(a,b,c,d)] forKey:key];};
    auto tone=[&](NSString *key,int hex,double last){auto c=rgb(hex);give(key,pow(c.redComponent,2.2)*1.1,pow(c.greenComponent,2.2)*1.1,pow(c.blueComponent,2.2)*1.1,last);};
    give(@"belt",low-.006,low+.006,high-.006,high+.006);tone(@"coatTone",paint,door.rust);tone(@"bandTone",std::max(0,band),band<0?0:1);
    give(@"doorLines",door.front,door.middle,door.rear,0);give(@"flanks",door.side,door.top,0,0);
    return m;
}
static SCNMaterial *carGlass(){
    static SCNMaterial *m=nil;if(m)return m;
    m=[SCNMaterial material];m.lightingModelName=SCNLightingModelPhysicallyBased;m.diffuse.contents=rgb(0x4d5f5a);
    m.metalness.contents=@.62;m.roughness.contents=@.04;m.transparency=.40;m.doubleSided=YES;m.writesToDepthBuffer=NO;return m;
}
static NSImage *plate(int serial){
    return drawn(256,128,^{
        wash(0,0,256,128,0xf1ecd9);wash(6,6,244,116,serial%2?0x1d3f78:0x7c241c);wash(11,11,234,106,0xf1ecd9);
        print(@"CLAIM STATE",128,11,21,serial%2?0x1d3f78:0x7c241c,@"HelveticaNeue-CondensedBold");
        print([NSString stringWithFormat:@"%c%c%c %03d",'A'+serial*7%26,'D'+serial*5%20,'C'+serial*11%22,(serial*137+27)%1000],128,34,66,serial%2?0x1d3f78:0x7c241c,@"HelveticaNeue-CondensedBold");
    });
}
static SCNNode *motor(SCNNode *parent,int model,int paint,bool driver=false,int band=-1){
    static int serial=0;serial++;
    const Trim &t=trim(model);const Shape &s=shape(model);
    auto car=node(parent,nil,{},0);
    auto shell=prop(car,t.name,coat(t.name,paint,band,.52,.86,{s.wide*.80,-s.cabinAt-s.cabin*.86,-s.cabinAt+(model==Pickup?.42:.10),-s.cabinAt+s.cabin*(model==Pickup?.68:.80),s.waist-.03,serial%3?.35*(serial%2):1.}));shell.name=t.name;
    auto glass=prop(car,[t.name stringByAppendingString:@"Glass"],[carGlass() copy]);glass.name=[t.name stringByAppendingString:@"Glass"];glass.castsShadow=NO;glass.renderingOrder=2;
    auto rubber=coat(t.name,0);rubber.shaderModifiers=nil;rubber.emission.contents=NSColor.blackColor;rubber.clearCoat.contents=@0;
    for(double side:{-1.,1.})for(double z:{t.front,t.rear}){
        auto wheel=node(car,nil,{side*t.hub,t.radius,z},0);wheel.name=@"wheel";
        auto tyre=prop(wheel,[t.name stringByAppendingString:@"Wheel"],rubber);if(side<0)tyre.eulerAngles=xyz({0,M_PI,0});
    }
    auto tag=plate(serial);
    for(double end:{-1.,1.}){
        auto n=node(car,[SCNPlane planeWithWidth:.32 height:.16],{0,model==Pickup||model==Van?.50:.46,end*(s.half+.012)},white);
        if(end<0)n.eulerAngles=xyz({0,M_PI,0});
        n.geometry.firstMaterial.diffuse.contents=tag;n.castsShadow=NO;
    }
    if(driver){
        // Seen through the tint: shoulders, a head and two hands on the wheel.
        constexpr int shirts[]={0x8c3b2e,0x39556e,0xd9d2c0,0x4d6141},skins[]={0xc98f6b,0x7d4f35,0xe0b08c},hairs[]={0x2a1d16,0x6f665d,0x8a5a2b};
        double seat=s.cabinAt*-1-.1,x=-.34,y=s.roof-.52;
        oval(car,{x,y-.18,seat},{.21,.27,.13},shirts[serial%4]);oval(car,{x,y+.2,seat-.02},{.085,.115,.1},skins[serial%3]);
        oval(car,{x,y+.245,seat+.015},{.092,.1,.105},hairs[serial/2%3]);
        for(double side:{-1.,1.})pipe3(car,{x+side*.17,y-.08,seat-.04},{x+side*.12,y-.12,seat-.42},.04,skins[serial%3]);
    }
    for(int i=0;i<4;i++){
        auto patch=oval(car,{0,.021+.001*i,0},{s.wide+.05+i*.075,.001,s.half-.3+i*.077},0x0d1015);
        patch.opacity=.22-.037*i;patch.castsShadow=NO;
    }
    return car;
}
static void spinWheels(SCNNode *car,double angle){
    for(SCNNode *child in car.childNodes)if([child.name isEqualToString:@"wheel"])child.eulerAngles=xyz({-angle,0,0});
}
// Push panels and glass in where somebody landed, from the untouched mesh every time.
// core: how high up the middle of the body is that they are pushed towards. A cab is shorter and taller than a car.
static double inward(double z,double low,double high){return low+.9>high-.9?(low+high)/2:std::clamp(z,low+.9,high-.9);}
static void crumple(SCNNode *car,const Chassis::Dent *dents,int count,double core=.45){
    for(SCNNode *body in car.childNodes){
        if(!body.name||[body.name isEqualToString:@"wheel"])continue;
        bool pane=[body.name hasSuffix:@"Glass"];auto whole=geometry(body.name);
        auto source=[whole geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject,normals=[whole geometrySourcesForSemantic:SCNGeometrySourceSemanticNormal].firstObject;
        NSInteger n=source.vectorCount;std::vector<F3> p(n),q(n);
        auto read=[&](SCNGeometrySource *s,std::vector<F3> &out){auto base=(const char*)s.data.bytes+s.dataOffset;for(NSInteger i=0;i<n;i++){float f[3];memcpy(f,base+i*s.dataStride,12);out[i]={f[0],f[1],f[2]};}};
        read(source,p);read(normals,q);bool hit=false;
        F3 low=p[0],high=p[0];for(auto &v:p){low=simd_min(low,v);high=simd_max(high,v);}
        for(int k=0;k<count;k++){
            // Physics frame: forward, up, right. The meshes face -z.
            V d=dents[k].at;F3 at=simd_clamp(F3{float(d.z),float(d.y),float(-d.x)},pane?F3{-9,-9,-9}:low,pane?F3{9,9,9}:high);
            float deep=float(dents[k].deep)*1.9f;
            for(NSInteger i=0;i<n;i++){
                float r=simd_length(p[i]-at)/.62f;if(r>=1)continue;
                float w=(1-r*r)*(1-r*r)*(1+.35f*sinf(p[i].x*31+p[i].z*23));hit=true;
                F3 in=simd_normalize(F3{0,float(core),float(inward(p[i].z,low.z,high.z))}-p[i]);p[i]+=in*(deep*w);
                q[i]=simd_normalize(q[i]+F3{.5f*sinf(p[i].z*40),0,.5f*cosf(p[i].x*37)}*w);
            }
        }
        auto src=[&](std::vector<F3> &v,NSString *kind){return [SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:v.data() length:n*sizeof(F3)] semantic:kind vectorCount:n floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:0 dataStride:sizeof(F3)];};
        auto skinned=[SCNGeometry geometryWithSources:@[src(p,SCNGeometrySourceSemanticVertex),src(q,SCNGeometrySourceSemanticNormal),[whole geometrySourcesForSemantic:SCNGeometrySourceSemanticTexcoord].firstObject] elements:whole.geometryElements];
        skinned.firstMaterial=body.geometry.firstMaterial;
        // Safety glass goes milky where it has been leaned on.
        if(pane){skinned.firstMaterial=[skinned.firstMaterial copy];skinned.firstMaterial.diffuse.contents=rgb(hit?0xc4cfcb:0x4d5f5a);skinned.firstMaterial.roughness.contents=hit?@.5:@.04;}
        body.geometry=skinned;
    }
}

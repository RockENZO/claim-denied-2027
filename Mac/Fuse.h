// flattenedClone bakes a set into one mesh but keeps one draw per material object, and box() makes a new material for
// every plank. Materials that agree in every setting are swapped for one of them first, so the planks really are merged.
// Anything see-through or with a shader of its own keeps its material and its place in the order.
#pragma once
namespace Fuse {
static bool describe(SCNMaterialProperty *p,NSMutableString *key){
    id what=p.contents;auto t=p.contentsTransform;
    if([what isKindOfClass:NSColor.class]){
        NSColor *c=[what colorUsingColorSpace:NSColorSpace.extendedSRGBColorSpace];if(!c||c.alphaComponent<1)return false;
        [key appendFormat:@"%a %a %a",c.redComponent,c.greenComponent,c.blueComponent];
    }else if([what isKindOfClass:NSNumber.class])[key appendFormat:@"n%a",[what doubleValue]];
    else [key appendFormat:@"%p",(__bridge void*)what];
    // A plain colour or number has no use for the way a picture would be laid on it.
    if(what&&![what isKindOfClass:NSColor.class]&&![what isKindOfClass:NSNumber.class]){
        [key appendFormat:@" %ld %ld %ld %ld %ld %a %ld %ld",(long)p.minificationFilter,(long)p.magnificationFilter,(long)p.mipFilter,(long)p.wrapS,(long)p.wrapT,p.maxAnisotropy,(long)p.mappingChannel,(long)p.textureComponents];
        for(double v:{t.m11,t.m12,t.m13,t.m14,t.m21,t.m22,t.m23,t.m24,t.m31,t.m32,t.m33,t.m34,t.m41,t.m42,t.m43,t.m44})[key appendFormat:@" %a",v];
    }
    [key appendFormat:@" x%a|",p.intensity];return true;
}
// Every setting that reaches the picture, or nil for a material that must stay itself.
static NSString *looks(SCNMaterial *m){
    if(m.shaderModifiers.count||m.program||m.transparency!=1||m.blendMode!=SCNBlendModeAlpha||!m.writesToDepthBuffer||!m.readsFromDepthBuffer)return nil;
    if(m.transparent.contents&&![m.transparent.contents isEqual:SCNMaterial.material.transparent.contents])return nil;
    auto key=[NSMutableString stringWithFormat:@"%@ %d %d %ld %ld %ld %d %a %a %ld|",m.lightingModelName,m.doubleSided,m.litPerPixel,(long)m.cullMode,(long)m.fillMode,(long)m.transparencyMode,m.locksAmbientWithDiffuse,m.shininess,m.fresnelExponent,(long)m.colorBufferWriteMask];
    for(SCNMaterialProperty *p in @[m.diffuse,m.ambient,m.specular,m.emission,m.reflective,m.multiply,m.normal,m.displacement,m.ambientOcclusion,m.selfIllumination,m.metalness,m.roughness,m.clearCoat,m.clearCoatRoughness,m.clearCoatNormal])
        if(!describe(p,key))return nil;
    return key;
}
}
static SCNNode *fused(SCNNode *set){
    auto one=[NSMutableDictionary<NSString*,SCNMaterial*> dictionary];
    [set enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){
        if(!n.geometry)return;
        bool swapped=false;auto materials=[NSMutableArray array];
        for(SCNMaterial *m in n.geometry.materials){
            SCNMaterial *use=m;
            if(NSString *key=Fuse::looks(m)){if(auto same=one[key])use=same;else one[key]=m;}
            swapped|=use!=m;[materials addObject:use];
        }
        if(swapped)n.geometry.materials=materials;
    }];
    return set.flattenedClone;
}

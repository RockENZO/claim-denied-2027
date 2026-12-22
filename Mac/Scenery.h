// Bundled static geometry: counts, interleaved float position/normal/UV, then uint32 triangle indices.
static NSImage *surface(NSString *name);
static SCNGeometry *geometry(NSString *name){
    static NSMutableDictionary *cache=[NSMutableDictionary dictionary];
    if(cache[name])return cache[name];
    NSData *data=[NSData dataWithContentsOfURL:[NSBundle.mainBundle URLForResource:name withExtension:@"mesh"]];
    if(data.length<8)abort();
    uint32_t header[2];memcpy(header,data.bytes,8);
    NSUInteger count=header[0],indices=header[1],offset=8+count*32;
    if(data.length!=offset+indices*4||indices%3)abort();
    auto src=[&](NSString *kind,int pos,int n){
        return [SCNGeometrySource geometrySourceWithData:data semantic:kind vectorCount:count floatComponents:YES componentsPerVector:n bytesPerComponent:4 dataOffset:8+pos dataStride:32];
    };
    auto tris=[SCNGeometryElement geometryElementWithData:[data subdataWithRange:NSMakeRange(offset,indices*4)] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:indices/3 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[src(SCNGeometrySourceSemanticVertex,0,3),src(SCNGeometrySourceSemanticNormal,12,3),src(SCNGeometrySourceSemanticTexcoord,24,2)] elements:@[tris]];
    cache[name]=geo;return geo;
}
static NSImage *negative(NSString *name){
    static NSMutableDictionary *cache=[NSMutableDictionary dictionary];if(cache[name])return cache[name];
    auto from=[NSBitmapImageRep imageRepWithData:surface(name).TIFFRepresentation];
    NSInteger w=from.pixelsWide,h=from.pixelsHigh,n=from.samplesPerPixel,step=from.bitsPerPixel/8;
    auto to=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nullptr pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:3 hasAlpha:NO isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w*3 bitsPerPixel:24];
    if(from.bitsPerSample!=8||from.isPlanar||n<1)abort();
    for(NSInteger y=0;y<h;y++){auto a=from.bitmapData+y*from.bytesPerRow;auto b=to.bitmapData+y*w*3;for(NSInteger x=0;x<w;x++)b[3*x]=b[3*x+1]=b[3*x+2]=255-a[x*step];}
    auto image=[[NSImage alloc]initWithSize:NSMakeSize(w,h)];[image addRepresentation:to];cache[name]=image;return image;
}
static SCNMaterial *skin(NSString *base,NSString *normal=nil,NSString *mask=nil){
    SCNMaterial *m=[SCNMaterial material];
    m.diffuse.contents=surface(base);
    m.diffuse.mipFilter=SCNFilterModeLinear;m.diffuse.maxAnisotropy=8;
    if(normal){m.normal.contents=surface(normal);m.normal.intensity=.64;}
    if(mask){
        // The masks are white where there is leaf. RGBZero reads white as clear, which drew the black card between
        // the leaves and cut the leaves out, so the mask goes in inverted.
        m.doubleSided=YES;m.transparencyMode=SCNTransparencyModeRGBZero;
        m.transparent.contents=negative(mask);m.transparent.mipFilter=SCNFilterModeLinear;
        m.shaderModifiers=@{SCNShaderModifierEntryPointFragment:
            @"#pragma transparent\n#pragma body\nif (_output.color.a < 0.46) discard_fragment();"};
    }
    return m;
}
static SCNNode *prop(SCNNode *parent,NSString *name,SCNMaterial *m,V p={}){
    SCNGeometry *g=[geometry(name) copy];g.firstMaterial=m;
    auto n=[SCNNode nodeWithGeometry:g];n.position=xyz(p);
    [parent addChildNode:n];return n;
}
static SCNMaterial *paintedMetal(NSString *model){
    SCNMaterial *m=skin([model stringByAppendingString:@"1"],[model stringByAppendingString:@"0"]);
    m.lightingModelName=SCNLightingModelPhysicallyBased;
    auto packed=surface([model stringByAppendingString:@"2"]);
    m.roughness.contents=packed;m.roughness.textureComponents=SCNColorMaskGreen;
    m.metalness.contents=packed;m.metalness.textureComponents=SCNColorMaskBlue;
    m.doubleSided=YES;return m;
}

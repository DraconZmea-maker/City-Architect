#pragma once
#include <cstring>
#include "../Core/Mobility.hpp"
namespace ca {
struct Dynamic {
    id<MTLBuffer> data=nil;
    array<NSUInteger,city::ShapeCount> count{};
    NSUInteger stride=0;
    template<class Groups> void upload(const Groups &groups,id<MTLDevice> dev){
        stride=sizeof(groups[0][0]);NSUInteger total=0;
        for(int i=0;i<city::ShapeCount;i++){count[i]=groups[i].size();total+=count[i];}
        if(!total){data=nil;return;}
        data=[dev newBufferWithLength:total*stride options:MTLResourceStorageModeShared];
        if(!data)return;
        auto *out=static_cast<unsigned char *>(data.contents);
        for(auto &v:groups)if(!v.empty()){
            std::memcpy(out,v.data(),v.size()*stride);out+=v.size()*stride;
        }
    }
    void draw(id<MTLRenderCommandEncoder> enc,const city::CityRenderer &models){
        if(!data)return;
        [enc setVertexBuffer:models.units offset:0 atIndex:0];
        NSUInteger offset=0;
        for(int i=0;i<city::ShapeCount;i++)if(count[i]){
            [enc setVertexBuffer:data offset:offset atIndex:3];
            [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:models.starts[i] vertexCount:models.sizes[i] instanceCount:count[i]];
            offset+=stride*count[i];
        }
    }
};
}

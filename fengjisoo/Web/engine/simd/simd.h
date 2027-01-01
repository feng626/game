#pragma once
// Portable subset used by the game, selected only on the web include path.
// Clang extended vectors retain .xy/.xyz swizzles and 16-byte float3 stride.
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstring>
using simd_float2=float __attribute__((ext_vector_type(2)));
using simd_float3=float __attribute__((ext_vector_type(3)));
using simd_float4=float __attribute__((ext_vector_type(4)));
using simd_int2=int __attribute__((ext_vector_type(2)));
using simd_int3=int __attribute__((ext_vector_type(3)));
using simd_int4=int __attribute__((ext_vector_type(4)));
struct simd_float4x4 {simd_float4 columns[4];};
inline constexpr simd_float4x4 matrix_identity_float4x4={{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
inline simd_float4 simd_make_float4(simd_float3 a,float w){return {a.x,a.y,a.z,w};}
inline float simd_dot(simd_float2 a,simd_float2 b){return a.x*b.x+a.y*b.y;}
inline float simd_dot(simd_float3 a,simd_float3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float simd_dot(simd_float4 a,simd_float4 b){return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;}
template<class T>inline float simd_length_squared(T a){return simd_dot(a,a);}
template<class T>inline float simd_length(T a){return __builtin_sqrtf(simd_dot(a,a));}
inline simd_float3 simd_cross(simd_float3 a,simd_float3 b){return a.yzx*b.zxy-a.zxy*b.yzx;}
inline bool simd_any(simd_int2 v){return (v.x|v.y)!=0;}
inline bool simd_any(simd_int3 v){return (v.x|v.y|v.z)!=0;}
inline bool simd_any(simd_int4 v){return (v.x|v.y|v.z|v.w)!=0;}
inline bool simd_all(simd_int2 v){return (v.x&v.y)!=0;}
inline bool simd_all(simd_int3 v){return (v.x&v.y&v.z)!=0;}
inline bool simd_all(simd_int4 v){return (v.x&v.y&v.z&v.w)!=0;}
#define WEB_VECTOR(T) \
inline T simd_abs(T p){return __builtin_elementwise_abs(p);} \
inline T simd_min(T a,T b){return a<b?a:b;} \
inline T simd_max(T a,T b){return a>b?a:b;} \
inline T simd_clamp(T x,T lo,T hi){return simd_min(hi,simd_max(lo,x));}
WEB_VECTOR(simd_float2)
WEB_VECTOR(simd_float3)
WEB_VECTOR(simd_float4)
#undef WEB_VECTOR
inline float simd_reduce_min(simd_float3 x){return std::min(x.x,std::min(x.y,x.z));}
inline float simd_reduce_max(simd_float3 x){return std::max(x.x,std::max(x.y,x.z));}
inline simd_float4x4 simd_transpose(const simd_float4x4& m){
    auto& p=m.columns;
    return {{{p[0].x,p[1].x,p[2].x,p[3].x},{p[0].y,p[1].y,p[2].y,p[3].y},
             {p[0].z,p[1].z,p[2].z,p[3].z},{p[0].w,p[1].w,p[2].w,p[3].w}}};
}
inline simd_float4 simd_mul(const simd_float4x4& a,simd_float4 b){
    auto& p=a.columns;return (p[0]*b.x+p[1]*b.y)+(p[2]*b.z+p[3]*b.w);
}
inline simd_float4x4 simd_mul(const simd_float4x4& a,const simd_float4x4& b){
    return {{simd_mul(a,b.columns[0]),simd_mul(a,b.columns[1]),simd_mul(a,b.columns[2]),simd_mul(a,b.columns[3])}};
}
// All inverse/determinant calls are affine model transforms.
inline float simd_determinant(const simd_float4x4& m){
    auto& p=m.columns;return simd_dot(p[0].xyz,simd_cross(p[1].xyz,p[2].xyz));
}
inline simd_float4x4 simd_inverse(const simd_float4x4& m){
    auto& p=m.columns;
    simd_float3 a=p[0].xyz,b=p[1].xyz,c=p[2].xyz,t=p[3].xyz;
    simd_float3 bc=simd_cross(b,c);float d=1.f/simd_dot(a,bc);
    auto row=[&](simd_float3 q){q*=d;return simd_make_float4(q,-simd_dot(q,t));};
    return simd_transpose({{row(bc),row(simd_cross(c,a)),row(simd_cross(a,b)),{0,0,0,1}}});
}
inline simd_float4 simd_quaternion(const simd_float4x4& m){
    auto& c=m.columns;float trace=c[0].x+c[1].y+c[2].z;
    simd_float4 q{};
    if(trace>0){
        float t=2*sqrtf(trace+1);
        q={(c[1].z-c[2].y)/t,(c[2].x-c[0].z)/t,(c[0].y-c[1].x)/t,.25f*t};
    }else{
        int i=c[0].x>c[1].y?0:1;if(c[2].z>c[i][i])i=2;
        int j=(i+1)%3,k=(i+2)%3;float t=2*sqrtf(1+c[i][i]-c[j][j]-c[k][k]);
        q[i]=.25f*t;q[j]=(c[i][j]+c[j][i])/t;q[k]=(c[i][k]+c[k][i])/t;q.w=(c[j][k]-c[k][j])/t;
    }
    return q/simd_length(q);
}
inline simd_float4 simd_slerp(simd_float4 a,simd_float4 b,float t){
    float d=simd_dot(a,b);if(d<0){b=-b;d=-d;}
    if(d>.9995f){auto q=a+(b-a)*t;return q/simd_length(q);}
    float angle=acosf(d);return (a*sinf(angle*(1-t))+b*sinf(angle*t))/sinf(angle);
}
inline simd_float4x4 simd_matrix4x4(simd_float4 q){
    float x=q.x,y=q.y,z=q.z,w=q.w;
    return {{{1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0},
             {2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0},
             {2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0},{0,0,0,1}}};
}


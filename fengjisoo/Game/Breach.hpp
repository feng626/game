#pragma once
#include "Carve.hpp"
namespace alley {
struct Scene;
struct CutPattern;
namespace breach {
// Coordinates stay local to the lot. The points of both wedges are the
// same at t=0, including the new rims where they bound the same material.
struct Parts {
    CarvingPtr serving,rest;
    V point=O,inward=O;
    int rims=0;
    explicit operator bool()const{return bool(serving)&&bool(rest);}
};
Parts grip(const Scene& scene,const CutPattern& grid,int slot,V tooth,V inward,float diameter,
           const CarvingPtr& stock={},const Mat* lining=nullptr);
Parts snap(const Scene& scene,int mesh,V tooth,V normal,V planePoint,bool pencil);
Parts impact(const Scene& scene,const CutPattern& grid,int slot,CarvingPtr shape,V corner,V axis);
// Split an already detached object exactly at a new plane, in its local
// frame. Both halves retain the original exterior and the new inside face.
Parts cleave(const Scene& scene,const CutPattern& grid,int slot,const CarvingPtr& stock,
             V point,V axis);
struct Fittings {
    CarvingPtr frame,fixture,pane;
    V normal=O;
};
Fittings loosen(const Scene& scene,int house,const CutPattern& grid,int slot,
                const CarvingPtr& stock,V nearPoint,bool takePane,bool takeFixture);
// Intersect a buried skirt with the street; the returned mesh is in its
// road-aligned contact frame. Embedded geometry stays below the street.
CarvingPtr foundation(const Scene& scene,const CutPattern& grid,int slot,const CarvingPtr& shape,
                      V plane,V up,M toRoad);
}
}

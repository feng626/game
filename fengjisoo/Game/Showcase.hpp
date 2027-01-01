#pragma once
#include "Play.hpp"

namespace alley {
struct Turntable {
    Game model;
    Body shape=Body::Case;
    float angle=.75f,pitch=.394f,scaleFactor=1,zoom=1,focusHeight=.39f,centerZ=0;
    float clock=0,clampAt=-5,velocity=0,manual=-9,offset=0;
    bool spinning=true;
    explicit Turntable(const Scene& scene):model(scene){
        model.size=1;model.p=v(0,11);model.time=1.78f;
    }
    void set(Body selected);
    void rotate(float yaw,float rise,float push=0);
    void center();
    void compose(Shot& shot,float aspect,float step,bool clampDown);
};
Shot portraitFrame(Game& model,Body b,float aspect);
Shot orchardPostcard(const Scene& scene);
Shot ferryPostcard(const Scene& scene);
Shot cinemaPostcard(const Scene& scene);
Shot homePostcard(const Scene& scene);
Shot canopyPostcard(const Scene& scene);
Shot treetopPostcard(const Scene& scene);
Shot sodaPostcard(const Scene& scene);
Shot roofPostcard(const Scene& scene);
}

#pragma once
#include "geometry.hpp"
#include <iomanip>
#include <ostream>

namespace cg {
enum class Boundary { Left, Bottom, Right, Top };
inline const char* boundaryName(Boundary b) {
    switch(b) {
        case Boundary::Left: return "LEFT x=2";
        case Boundary::Bottom: return "BOTTOM y=2";
        case Boundary::Right: return "RIGHT x=6";
        case Boundary::Top: return "TOP y=6";
    }
    return "";
}
inline double distance(Point p,Rect r,Boundary b) {
    switch(b) {
        case Boundary::Left: return p.x-r.left;
        case Boundary::Bottom: return p.y-r.bottom;
        case Boundary::Right: return r.right-p.x;
        case Boundary::Top: return r.top-p.y;
    }
    return 0;
}
struct ClipEvent { Point start,end; bool startIn,endIn; Polygon emitted; };
struct Stage { Boundary boundary; Polygon input,output; std::vector<ClipEvent> events; };
inline Polygon cleanPolygon(Polygon p) {
    Polygon out;
    for(const auto& q:p) if(out.empty() || !near(out.back(),q)) out.push_back(q);
    if(out.size()>1 && near(out.front(),out.back())) out.pop_back();
    return out;
}
inline Stage clipBoundary(const Polygon& polygon,Rect r,Boundary b,int& serial) {
    Stage stage{b,cleanPolygon(polygon),{},{}};
    if(stage.input.empty()) return stage;
    Point s=stage.input.back();
    for(const auto& p:stage.input) {
        const double ds=distance(s,r,b),dp=distance(p,r,b);
        const bool si=ds>=-eps, pi=dp>=-eps;
        ClipEvent event{s,p,si,pi,{}};
        if(si!=pi) {
            const double t=std::clamp(ds/(ds-dp),0.0,1.0);
            Point hit=mix(s,p,t);
            // Keep endpoint names when an intersection is an existing vertex.
            if(near(hit,s)) hit=s;
            else if(near(hit,p)) hit=p;
            else hit.name="I"+std::to_string(++serial);
            event.emitted.push_back(hit);
        }
        if(pi) event.emitted.push_back(p);
        event.emitted=cleanPolygon(event.emitted);
        for(const auto& q:event.emitted)
            if(stage.output.empty() || !near(stage.output.back(),q))
                stage.output.push_back(q);
        stage.events.push_back(event);
        s=p;
    }
    stage.output=cleanPolygon(stage.output);
    return stage;
}
inline std::vector<Stage> clipStages(Polygon p,Rect r) {
    validate(r);
    std::vector<Stage> stages;
    int serial=0;
    for(auto b:{Boundary::Left,Boundary::Bottom,Boundary::Right,Boundary::Top}) {
        stages.push_back(clipBoundary(p,r,b,serial));
        p=stages.back().output;
    }
    return stages;
}
inline Polygon sutherlandHodgman(const Polygon& p,Rect r) {
    return clipStages(p,r).back().output;
}
inline void printPolygon(std::ostream& out,const Polygon& p) {
    if(p.empty()) out<<"EMPTY";
    for(const auto& v:p)
        out<<v.name<<"("<<v.x<<","<<v.y<<") ";
    out<<"\n";
}
inline void printStages(std::ostream& out,const Polygon& p,Rect r) {
    out<<std::fixed<<std::setprecision(9);
    for(const auto& stage:clipStages(p,r)) {
        out<<"Boundary "<<static_cast<int>(stage.boundary)<<"\nINPUT ";
        printPolygon(out,stage.input);
        for(const auto& e:stage.events) {
            out<<e.start.name<<" -> "<<e.end.name<<" "
               <<(e.startIn?"IN":"OUT")<<"->"<<(e.endIn?"IN":"OUT")<<" : ";
            printPolygon(out,e.emitted);
        }
        out<<"OUTPUT "; printPolygon(out,stage.output);
        out<<"SIGNED_AREA "<<area(stage.output)<<"\n";
    }
}
} // namespace cg

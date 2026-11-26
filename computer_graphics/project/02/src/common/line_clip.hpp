#pragma once
#include "geometry.hpp"
#include <functional>
#include <optional>

namespace cg {
struct Segment { Point a,b; };
using Visible = std::optional<Segment>;
inline unsigned outcode(Point p,Rect r) {
    return (p.x<r.left?1u:0u)|(p.x>r.right?2u:0u)|
           (p.y<r.bottom?4u:0u)|(p.y>r.top?8u:0u);
}
inline Visible cohenSutherland(Segment s,Rect r) {
    validate(r);
    for(int iterations=0;iterations<16;++iterations) {
        unsigned a=outcode(s.a,r),b=outcode(s.b,r);
        if(!(a|b)) return s;
        if(a&b) return std::nullopt;
        unsigned c=a?a:b;
        Point q;
        if(c&1) {
            q=mix(s.a,s.b,(r.left-s.a.x)/(s.b.x-s.a.x)); q.x=r.left;
        } else if(c&2) {
            q=mix(s.a,s.b,(r.right-s.a.x)/(s.b.x-s.a.x)); q.x=r.right;
        } else if(c&4) {
            q=mix(s.a,s.b,(r.bottom-s.a.y)/(s.b.y-s.a.y)); q.y=r.bottom;
        } else {
            q=mix(s.a,s.b,(r.top-s.a.y)/(s.b.y-s.a.y)); q.y=r.top;
        }
        if(a) s.a=q; else s.b=q;
    }
    throw std::runtime_error("Cohen-Sutherland did not converge");
}
inline Visible liangBarsky(Segment s,Rect r) {
    validate(r);
    const double dx=s.b.x-s.a.x,dy=s.b.y-s.a.y;
    const double p[]={-dx,dx,-dy,dy};
    const double q[]={s.a.x-r.left,r.right-s.a.x,s.a.y-r.bottom,r.top-s.a.y};
    double enter=0,leave=1;
    for(int i=0;i<4;++i) {
        if(p[i]==0) { if(q[i]<0) return std::nullopt; continue; }
        const double t=q[i]/p[i];
        if(p[i]<0) enter=std::max(enter,t);
        else leave=std::min(leave,t);
        if(enter>leave) return std::nullopt;
    }
    return Segment{mix(s.a,s.b,enter),mix(s.a,s.b,leave)};
}
inline Visible midpointClip(Segment s,Rect r,double tolerance=1e-7) {
    validate(r);
    if(!(tolerance>0)) throw std::invalid_argument("Positive tolerance required");
    std::vector<Segment> pieces;
    // Subdivision uses outcodes only: no analytic line/boundary intersections.
    std::function<void(Point,Point,int)> split=[&](Point a,Point b,int depth) {
        const auto ca=outcode(a,r),cb=outcode(b,r);
        if(ca&cb) return;
        if(!(ca|cb)) { pieces.push_back({a,b}); return; }
        if(std::hypot(b.x-a.x,b.y-a.y)<=tolerance || depth>=60) {
            Point m=mix(a,b,0.5);
            // Retain an interval enclosure for isolated corner contacts as well.
            pieces.push_back({m,m});
            return;
        }
        Point m=mix(a,b,0.5);
        split(a,m,depth+1); split(m,b,depth+1);
    };
    split(s.a,s.b,0);
    if(pieces.empty()) return std::nullopt;
    return Segment{pieces.front().a,pieces.back().b};
}
using LineAlgorithm = Visible (*)(Segment,Rect);
inline Visible midpointDefault(Segment s,Rect r) { return midpointClip(s,r); }
inline std::vector<Polygon> clipPolyline(const Polygon& p,Rect r,LineAlgorithm algorithm) {
    std::vector<Polygon> paths;
    bool connected=false;
    for(size_t i=1;i<p.size();++i) {
        auto segment=algorithm({p[i-1],p[i]},r);
        if(!segment) { connected=false; continue; }
        if(connected && near(paths.back().back(),segment->a,3e-7))
            paths.back().push_back(segment->b);
        else paths.push_back({segment->a,segment->b});
        // An outside shared vertex must never join two visible runs.
        connected=contains(r,p[i]);
    }
    return paths;
}
} // namespace cg

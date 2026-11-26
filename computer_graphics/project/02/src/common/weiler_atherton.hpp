#pragma once
#include "polygon_clip.hpp"

namespace cg {
struct WANode { Point p; int crossing=-1; };
struct WACrossing {
    Point p;
    size_t subjectEdge,windowEdge;
    double subjectT,windowT;
    bool entry=false,visited=false;
};
// Attempt for a simple polygon and a rectangle in general position.
// Tangencies, coincident edges, and vertex/corner intersections are rejected explicitly.
inline std::vector<Polygon> weilerAtherton(Polygon subject,Rect r) {
    validate(r); subject=cleanPolygon(subject);
    if(subject.size()<3) return {};
    if(area(subject)<0) std::reverse(subject.begin(),subject.end());
    Polygon window={{r.left,r.bottom,""},{r.right,r.bottom,""},
                    {r.right,r.top,""},{r.left,r.top,""}};
    std::vector<WACrossing> xs;
    for(size_t i=0;i<subject.size();++i) for(size_t j=0;j<4;++j) {
        Point a=subject[i],b=subject[(i+1)%subject.size()];
        Point c=window[j],d=window[(j+1)%4];
        const double ux=b.x-a.x,uy=b.y-a.y,vx=d.x-c.x,vy=d.y-c.y;
        const double det=ux*vy-uy*vx;
        if(std::abs(det)<eps) {
            if(std::abs(cross(a,b,c))<eps &&
               std::max(std::min(a.x,b.x),std::min(c.x,d.x))<=
                   std::min(std::max(a.x,b.x),std::max(c.x,d.x))+eps &&
               std::max(std::min(a.y,b.y),std::min(c.y,d.y))<=
                   std::min(std::max(a.y,b.y),std::max(c.y,d.y))+eps)
                throw std::domain_error("WA attempt: overlapping boundary unsupported");
            continue;
        }
        double t=((c.x-a.x)*vy-(c.y-a.y)*vx)/det;
        double u=((c.x-a.x)*uy-(c.y-a.y)*ux)/det;
        if(t<-eps || t>1+eps || u<-eps || u>1+eps) continue;
        if(t<eps || t>1-eps || u<eps || u>1-eps)
            throw std::domain_error("WA attempt: vertex/corner contact unsupported");
        const bool entry=det<0;
        xs.push_back({mix(a,b,t),i,j,t,u,entry,false});
    }
    if(xs.empty()) {
        if(contains(r,subject.front())) return {subject};
        if(inPolygon(subject,window.front())) return {window};
        return {};
    }
    auto insert=[&](const Polygon& p,bool onSubject) {
        std::vector<WANode> nodes;
        for(size_t i=0;i<p.size();++i) {
            nodes.push_back({p[i],-1});
            std::vector<int> ids;
            for(size_t k=0;k<xs.size();++k)
                if((onSubject?xs[k].subjectEdge:xs[k].windowEdge)==i)
                    ids.push_back(static_cast<int>(k));
            std::sort(ids.begin(),ids.end(),[&](int a,int b) {
                return (onSubject?xs[a].subjectT:xs[a].windowT) <
                       (onSubject?xs[b].subjectT:xs[b].windowT);
            });
            for(int id:ids) nodes.push_back({xs[id].p,id});
        }
        return nodes;
    };
    auto sn=insert(subject,true),wn=insert(window,false);
    std::vector<size_t> si(xs.size()),wi(xs.size());
    for(size_t i=0;i<sn.size();++i) if(sn[i].crossing>=0) si[sn[i].crossing]=i;
    for(size_t i=0;i<wn.size();++i) if(wn[i].crossing>=0) wi[wn[i].crossing]=i;
    std::vector<Polygon> result;
    for(size_t start=0;start<xs.size();++start) {
        if(!xs[start].entry || xs[start].visited) continue;
        Polygon out;
        bool onSubject=true,closed=false;
        size_t index=si[start];
        for(size_t guard=0;guard<4*(sn.size()+wn.size());++guard) {
            const auto& node=onSubject?sn[index]:wn[index];
            if(node.crossing==static_cast<int>(start) && !out.empty()) {
                closed=true; break;
            }
            out.push_back(node.p);
            if(node.crossing>=0) {
                auto& hit=xs[node.crossing]; hit.visited=true;
                if(onSubject && !hit.entry) { onSubject=false; index=wi[node.crossing]; }
                else if(!onSubject && hit.entry) { onSubject=true; index=si[node.crossing]; }
            }
            index=(index+1)%(onSubject?sn.size():wn.size());
        }
        if(!closed) throw std::runtime_error("WA boundary walk did not close");
        result.push_back(cleanPolygon(out));
    }
    return result;
}
} // namespace cg

#include "../common/polygon_clip.hpp"
#include "../common/line_clip.hpp"
#include "../common/weiler_atherton.hpp"
#include <iostream>
#include <random>

namespace {
int checks=0;
void require(bool ok,const std::string& message) {
    ++checks;
    if(!ok) throw std::runtime_error(message);
}
void point(cg::Point a,cg::Point b,const char* label,double tolerance=1e-8) {
    require(cg::near(a,b,tolerance),label);
}
void matrices() {
    using namespace cg;
    Point p{2,3,"P"};
    point(translate(4,-2)(p),{6,1,""},"translate known point");
    point(scale(-2,0.5)(p),{-4,1.5,""},"signed scale");
    point(rotate(pi/2)(p),{-3,2,""},"90 degree rotation");
    point(shear(2,0)(p),{8,3,""},"shear x");
    point(scale(1,-1)(p),{2,-3,""},"reflect x");
    point(scale(-1,1)(p),{-2,3,""},"reflect y");
    point(scale(-1,-1)(p),{-2,-3,""},"reflect origin");
    point(along(pi/4,scale(1,-1))(p),{3,2,""},"reflect y=x");
    point(about({1,1,""},rotate(pi/2))({2,1,""}),{1,2,""},"pivot");
    point(about(p,scale(2,3))(p),p,"pivot fixed");
    point(worldToFrame({1,2,""},pi/2)({1,3,""}),{1,0,""},"local frame");
    point(windowToViewport({2,6,2,6},{10,210,20,120})({4,4,""}),
          {110,70,""},"window viewport center");
    point(windowToViewport({2,6,2,6},{10,210,20,120})({2,2,""}),
          {10,20,""},"viewport corner");
    point(scale(0,0)(p),{0,0,""},"zero scale");
    Mat3 homogeneous; homogeneous.a[2][2]=2;
    point(homogeneous(p),{1,1.5,""},"overall homogeneous scale");
    homogeneous.a[2][2]=0;
    bool invalidW=false;
    try { (void)homogeneous(p); } catch(const std::domain_error&) { invalidW=true; }
    require(invalidW,"homogeneous zero w rejected");
    point(about({1,1,""},along(pi/4,scale(1,-1)))({3,2,""}),
          {2,3,""},"arbitrary reference line reflection");
    point((translate(1,0)*scale(2,2))(p),{5,6,""},"rightmost first");
    point((scale(2,2)*translate(1,0))(p),{6,6,""},"noncommutativity");
    std::mt19937 rng(615); std::uniform_real_distribution<double> d(-100,100);
    for(int i=0;i<500;++i) {
        Point q{d(rng),d(rng),""}; double t=d(rng);
        point(rotate(-t)(rotate(t)(q)),q,"inverse rotation",1e-10);
        point(translate(-7,3)(translate(7,-3)(q)),q,"inverse translation");
    }
    std::cout<<"PASS matrices: hand points, pivot, direction, frame, viewport, inverse\n";
}
void polygons() {
    using namespace cg;
    const Rect w=assignmentWindow();
    const auto stages=clipStages(assignmentPolygon(),w);
    const std::vector<Polygon> expected={
        {{2,11.0/3,"I1"},{4,1,"A"},{5,4,"B"},{8,1,"C"},{6,8,"D"},{2,28.0/5,"I2"}},
        {{2,11.0/3,"I1"},{13.0/4,2,"I3"},{13.0/3,2,"I4"},{5,4,"B"},
         {7,2,"I5"},{54.0/7,2,"I6"},{6,8,"D"},{2,28.0/5,"I2"}},
        {{2,11.0/3,"I1"},{13.0/4,2,"I3"},{13.0/3,2,"I4"},{5,4,"B"},
         {6,3,"I7"},{6,8,"D"},{2,28.0/5,"I2"}},
        {{2,11.0/3,"I1"},{13.0/4,2,"I3"},{13.0/3,2,"I4"},{5,4,"B"},
         {6,3,"I7"},{6,6,"I8"},{8.0/3,6,"I9"},{2,28.0/5,"I2"}}
    };
    for(size_t k=0;k<stages.size();++k) {
        require(stages[k].output.size()==expected[k].size(),"stage vertex count");
        for(size_t i=0;i<expected[k].size();++i) {
            point(stages[k].output[i],expected[k][i],"hand-derived rational vertex");
            require(stages[k].output[i].name==expected[k][i].name,"vertex labels");
        }
    }
    auto result=stages.back().output;
    require(std::abs(area(result)-1519.0/120)<eps,"independent rational area");
    for(auto p:result) require(contains(w,p),"output inside");
    auto twice=sutherlandHodgman(result,w);
    require(twice.size()==result.size(),"idempotent count");
    for(size_t i=0;i<result.size();++i) point(result[i],twice[i],"idempotent vertices");
    require(sutherlandHodgman({},w).empty(),"empty polygon");
    require(sutherlandHodgman({{0,0,""},{1,0,""},{1,1,""}},w).empty(),"outside");
    Polygon covering={{0,0,""},{8,0,""},{8,8,""},{0,8,""}};
    require(std::abs(area(sutherlandHodgman(covering,w))-16)<eps,"covering window");
    Polygon boundary={{2,2,""},{6,2,""},{6,6,""},{2,6,""},{2,2,""}};
    require(sutherlandHodgman(boundary,w).size()==4,"duplicate close/boundary");
    Polygon reversed=assignmentPolygon(); std::reverse(reversed.begin(),reversed.end());
    require(std::abs(area(sutherlandHodgman(reversed,w))+area(result))<eps,"winding reverse");
    Polygon tangent={{0,0,""},{2,2,""},{0,4,""}};
    require(sutherlandHodgman(tangent,w).size()==1,"single vertex touch");
    Polygon touching={{0,2,""},{2,2,""},{2,6,""},{0,6,""}};
    require(sutherlandHodgman(touching,w).size()==2,"shared edge touch");
    int serial=0;
    auto toleranceCase=clipBoundary(
        {{2-2e-9,0,"S"},{2-0.5e-9,100,"P"},{3,50,"Q"}},
        w,Boundary::Left,serial);
    for(auto p:toleranceCase.output)
        require(p.y>=-eps && p.y<=100+eps,"tolerance must not extrapolate an input edge");
    // Independent even-odd point-in-polygon oracle, avoiding boundary-near samples.
    int compared=0;
    for(int ix=0;ix<150;++ix) for(int iy=0;iy<150;++iy) {
        Point q{0.019+ix*0.061,0.037+iy*0.059,""};
        bool nearEdge=false; auto original=assignmentPolygon();
        for(size_t i=0;i<original.size();++i)
            nearEdge |= std::abs(cross(original[i],original[(i+1)%original.size()],q))<1e-7;
        if(nearEdge) continue;
        require(inPolygon(result,q)==(contains(w,q)&&inPolygon(original,q)),
                "independent even-odd intersection membership");
        ++compared;
    }
    std::cout<<"PASS polygons: stage counts 6,8,7,8; rational vertices; "
             <<compared<<" membership samples; signed area="<<area(result)<<"\n";
}
void compare(cg::Visible a,cg::Visible b,const char* label,double tolerance=3e-7) {
    require(bool(a)==bool(b),label);
    if(a&&b) {
        point(a->a,b->a,label,tolerance); point(a->b,b->b,label,tolerance);
    }
}
void lines() {
    using namespace cg;
    Rect w{2,6,2,6};
    const std::vector<Segment> cases={
        {{0,4,""},{8,4,""}},{{4,0,""},{4,8,""}},{{0,0,""},{8,8,""}},
        {{0,4,""},{4,0,""}},{{0,1,""},{8,1,""}},{{2,2,""},{6,2,""}},
        {{4,4,""},{4,4,""}},{{1,1,""},{1,1,""}},{{6,0,""},{6,8,""}},
        {{8,4,""},{0,4,""}},{{1,7,""},{7,1,""}},{{0,0,""},{1,1,""}}
    };
    for(auto s:cases) {
        auto ref=liangBarsky(s,w);
        compare(cohenSutherland(s,w),ref,"fixed CS case");
        compare(midpointClip(s,w),ref,"fixed midpoint case");
    }
    point(cohenSutherland(cases[0],w)->a,{2,4,""},"horizontal hand endpoint");
    point(liangBarsky(cases[2],w)->b,{6,6,""},"diagonal hand endpoint");
    std::mt19937 rng(615); std::uniform_real_distribution<double> d(-4,12);
    for(int i=0;i<2000;++i) {
        Segment s{{d(rng),d(rng),""},{d(rng),d(rng),""}};
        auto ref=liangBarsky(s,w);
        compare(cohenSutherland(s,w),ref,"random CS vs parameter inequalities");
        compare(midpointClip(s,w),ref,"random midpoint vs parameter inequalities");
        if(ref) {
            require(contains(w,ref->a)&&contains(w,ref->b),"clipped endpoint inside");
            require(std::abs(cross(s.a,s.b,ref->a))<1e-7,"endpoint collinear");
        }
    }
    Polygon p={{3,3,""},{8,4,""},{3,5,""}};
    for(auto algorithm:{cohenSutherland,midpointDefault,liangBarsky}) {
        auto paths=clipPolyline(p,w,algorithm);
        require(paths.size()==2,"outside vertex must split polyline");
        require(clipPolyline({},w,algorithm).empty(),"empty polyline");
        require(clipPolyline({{3,3,""}},w,algorithm).empty(),"one vertex no segment");
    }
    require(contains(w,{2,2,""}) && !contains(w,{1,2,""}),"point clipping boundary");
    std::cout<<"PASS lines: 12 fixed cases, 2000 deterministic random cases per algorithm; "
               "polyline disconnection; midpoint tolerance=1e-7 world units\n";
}
void weiler() {
    using namespace cg;
    Rect w{2,6,3,6};
    Polygon u={{1,1,""},{7,1,""},{7,7,""},{5,7,""},
               {5,2,""},{3,2,""},{3,7,""},{1,7,""}};
    auto out=weilerAtherton(u,w);
    require(out.size()==2,"WA two disconnected components");
    double total=0; for(const auto& p:out) total+=std::abs(area(p));
    require(std::abs(total-6)<eps,"WA split area independently 2*(1*3)");
    auto reversed=u; std::reverse(reversed.begin(),reversed.end());
    require(weilerAtherton(reversed,w).size()==2,"WA winding normalization");
    Polygon inside={{3,4,""},{5,4,""},{5,5,""},{3,5,""}};
    require(weilerAtherton(inside,w).size()==1,"WA inside no crossings");
    require(weilerAtherton({{0,0,""},{8,0,""},{8,8,""},{0,8,""}},w).size()==1,
            "WA window inside polygon");
    require(weilerAtherton({{0,0,""},{1,0,""},{1,1,""}},w).empty(),"WA disjoint");
    bool rejected=false;
    try { (void)weilerAtherton({{2,3,""},{4,3,""},{4,5,""}},w); }
    catch(const std::domain_error&) { rejected=true; }
    require(rejected,"WA unsupported degeneracy explicit");
    int samples=0;
    for(int i=0;i<100;++i) for(int j=0;j<100;++j) {
        Point q{0.023+i*0.079,0.041+j*0.077,""};
        bool visible=false; for(const auto& p:out) visible|=inPolygon(p,q);
        require(visible==(contains(w,q)&&inPolygon(u,q)),"WA independent membership");
        ++samples;
    }
    std::cout<<"PASS WA attempt: 2 components, area=6; containment/disjoint; "
             <<samples<<" membership samples; degeneracies explicitly unsupported\n";
}
}
int main(int argc,char** argv) {
    const std::string group=argc>1?argv[1]:"all";
    try {
        if(group=="all" || group=="matrix") matrices();
        if(group=="all" || group=="polygon") polygons();
        if(group=="all" || group=="line") lines();
        if(group=="all" || group=="weiler") weiler();
        if(checks==0) throw std::runtime_error("Unknown test group");
        std::cout<<"PASS total assertions="<<checks<<"\n";
    } catch(const std::exception& e) {
        std::cerr<<"FAIL assertion "<<checks<<": "<<e.what()<<"\n"; return 1;
    }
}

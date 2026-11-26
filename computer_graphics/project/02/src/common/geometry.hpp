#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace cg {
constexpr double eps = 1e-9;
constexpr double pi = 3.14159265358979323846;
struct Point {
    double x = 0, y = 0;
    std::string name;
};
using Polygon = std::vector<Point>;
struct Rect { double left, right, bottom, top; };
inline Point mix(const Point& a, const Point& b, double t) {
    return {a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), ""};
}
inline bool near(const Point& a, const Point& b, double tol = eps) {
    return std::hypot(a.x - b.x, a.y - b.y) <= tol;
}
inline double cross(const Point& a, const Point& b, const Point& c) {
    return (b.x-a.x)*(c.y-a.y) - (b.y-a.y)*(c.x-a.x);
}
inline double area(const Polygon& p) {
    double s = 0;
    for (size_t i=0; i<p.size(); ++i) {
        const auto& a=p[i]; const auto& b=p[(i+1)%p.size()];
        s += a.x*b.y-a.y*b.x;
    }
    return s/2;
}
inline bool contains(Rect r, const Point& p) {
    return p.x>=r.left-eps && p.x<=r.right+eps &&
           p.y>=r.bottom-eps && p.y<=r.top+eps;
}
inline void validate(Rect r) {
    if (!(r.left<r.right && r.bottom<r.top))
        throw std::invalid_argument("Clipping rectangle must have positive width and height");
}
inline bool inPolygon(const Polygon& p, Point q) {
    bool inside=false;
    for(size_t i=0,j=p.size()-1; i<p.size(); j=i++) {
        const auto& a=p[j]; const auto& b=p[i];
        if(std::abs(cross(a,b,q))<eps &&
           q.x>=std::min(a.x,b.x)-eps && q.x<=std::max(a.x,b.x)+eps &&
           q.y>=std::min(a.y,b.y)-eps && q.y<=std::max(a.y,b.y)+eps) return true;
        if((a.y>q.y)!=(b.y>q.y) &&
           q.x<(b.x-a.x)*(q.y-a.y)/(b.y-a.y)+a.x) inside=!inside;
    }
    return inside;
}
struct Mat3 {
    std::array<std::array<double,3>,3> a{{{1,0,0},{0,1,0},{0,0,1}}};
    Point operator()(const Point& p) const {
        const double w=a[2][0]*p.x+a[2][1]*p.y+a[2][2];
        if(std::abs(w)<eps) throw std::domain_error("Homogeneous w is zero");
        return {(a[0][0]*p.x+a[0][1]*p.y+a[0][2])/w,
                (a[1][0]*p.x+a[1][1]*p.y+a[1][2])/w,p.name};
    }
};
inline Mat3 operator*(const Mat3& a, const Mat3& b) {
    Mat3 c;
    for(int i=0;i<3;++i) for(int j=0;j<3;++j) {
        c.a[i][j]=0;
        for(int k=0;k<3;++k) c.a[i][j]+=a.a[i][k]*b.a[k][j];
    }
    return c;
}
inline Mat3 translate(double x,double y) {
    Mat3 m; m.a[0][2]=x; m.a[1][2]=y; return m;
}
inline Mat3 scale(double x,double y) {
    Mat3 m; m.a[0][0]=x; m.a[1][1]=y; return m;
}
inline Mat3 rotate(double radians) {
    Mat3 m; const double c=std::cos(radians),s=std::sin(radians);
    m.a[0][0]=c; m.a[0][1]=-s; m.a[1][0]=s; m.a[1][1]=c; return m;
}
inline Mat3 shear(double x,double y) {
    Mat3 m; m.a[0][1]=x; m.a[1][0]=y; return m;
}
inline Mat3 about(Point f,Mat3 m) {
    return translate(f.x,f.y)*m*translate(-f.x,-f.y);
}
inline Mat3 along(double theta,Mat3 m) {
    return rotate(theta)*m*rotate(-theta);
}
inline Mat3 worldToFrame(Point origin,double theta) {
    return rotate(-theta)*translate(-origin.x,-origin.y);
}
inline Mat3 windowToViewport(Rect w,Rect v) {
    validate(w); validate(v);
    return translate(v.left,v.bottom) *
        scale((v.right-v.left)/(w.right-w.left),(v.top-v.bottom)/(w.top-w.bottom)) *
        translate(-w.left,-w.bottom);
}
inline Polygon transformed(const Polygon& p,const Mat3& m) {
    Polygon out; for(const auto& v:p) out.push_back(m(v)); return out;
}
inline Polygon assignmentPolygon() {
    return {{4,1,"A"},{5,4,"B"},{8,1,"C"},{6,8,"D"},{1,5,"E"}};
}
inline Rect assignmentWindow() { return {2,6,2,6}; }
} // namespace cg

#pragma once
#include <GLUT/glut.h>
#include "geometry.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace ui {
inline int width=1180,height=760;
inline bool checking=false;
inline std::string capturePath;
inline void text(double x,double y,const std::string& s) {
    glRasterPos2d(x,y);
    for(unsigned char c:s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18,c);
}
inline std::string pointText(cg::Point p) {
    std::ostringstream out;
    out.precision(5); out<<p.name<<" ("<<p.x<<", "<<p.y<<")"; return out.str();
}
inline void overlay() {
    glViewport(0,0,width,height);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0,width,0,height);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glColor3d(0.12,0.12,0.12);
}
inline void begin(const std::string& title) {
    glClear(GL_COLOR_BUFFER_BIT); overlay();
    text(24,height-28,title);
}
inline void view(int side,cg::Rect world={0,10,0,10}) {
    const int x=side*width/2+24,y=200;
    const int w=width/2-48,h=height-260;
    const double units=std::max((world.right-world.left)/w,(world.top-world.bottom)/h);
    const double cx=(world.left+world.right)/2,cy=(world.top+world.bottom)/2;
    glViewport(x,y,w,h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(cx-w*units/2,cx+w*units/2,cy-h*units/2,cy+h*units/2);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}
inline void path(const cg::Polygon& p,bool closed,double r,double g,double b,bool labels=true) {
    glColor3d(r,g,b); glLineWidth(2);
    glBegin(closed?GL_LINE_LOOP:GL_LINE_STRIP);
    for(const auto& q:p) glVertex2d(q.x,q.y);
    glEnd();
    glPointSize(5); glBegin(GL_POINTS);
    for(const auto& q:p) glVertex2d(q.x,q.y);
    glEnd();
    if(labels) for(const auto& q:p) text(q.x+0.07,q.y+0.12,q.name);
}
inline void rectangle(cg::Rect r) {
    path({{r.left,r.bottom,""},{r.right,r.bottom,""},{r.right,r.top,""},
          {r.left,r.top,""}},true,0.1,0.55,0.28,false);
}
inline void axes() {
    glColor3d(0.7,0.7,0.7);
    glBegin(GL_LINES);
    glVertex2d(0,0); glVertex2d(9.5,0);
    glVertex2d(0,0); glVertex2d(0,9.5); glEnd();
    for(int i=0;i<=9;++i) {
        text(i,-0.3,std::to_string(i)); if(i) text(-0.35,i,std::to_string(i));
    }
}
inline void table(int side,const std::string& title,const cg::Polygon& p) {
    overlay(); int x=24+side*width/2;
    text(x,174,title);
    for(size_t i=0;i<p.size();++i) {
        int col=static_cast<int>(i)/6,row=static_cast<int>(i)%6;
        text(x+col*180,150-row*20,pointText(p[i]));
    }
    if(p.empty()) text(x,150,"EMPTY");
}
inline void finish() {
    glFinish();
    if(!checking && capturePath.empty()) return;
    GLint vp[4];
    glGetIntegerv(GL_VIEWPORT,vp);
    // overlay() is called before finish(), restoring the full framebuffer viewport.
    std::vector<unsigned char> pixels(static_cast<size_t>(width)*height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1); glReadBuffer(GL_FRONT);
    glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    size_t colored=0,blueLeft=0,blueRight=0;
    for(size_t i=0;i<pixels.size();i+=3) {
        if(*std::min_element(pixels.begin()+i,pixels.begin()+i+3)<180) ++colored;
        if(pixels[i]<70 && pixels[i+1]<130 && pixels[i+2]>150) {
            if((i/3)%width<static_cast<size_t>(width/2)) ++blueLeft;
            else ++blueRight;
        }
    }
    const bool passed=colored>500 && blueLeft>50 && blueRight>50 &&
                      glGetError()==GL_NO_ERROR;
    if(!capturePath.empty()) {
        std::ofstream out(capturePath,std::ios::binary);
        out<<"P6\n"<<width<<" "<<height<<"\n255\n";
        for(int y=height-1;y>=0;--y)
            out.write(reinterpret_cast<const char*>(pixels.data()+y*width*3),width*3);
        if(!out) { std::cerr<<"Cannot write framebuffer capture\n"; std::exit(1); }
    }
    std::cout<<(passed?"PASS":"FAIL")<<" framebuffer "<<width<<"x"<<height
             <<" nonwhite_pixels="<<colored<<" blue_left="<<blueLeft
             <<" blue_right="<<blueRight<<"\n";
    std::exit(passed?0:1);
}
inline void reshape(int w,int h) {
    width=std::max(720,w); height=std::max(600,h);
    // Request a minimum usable layout rather than drawing beyond a small drawable.
    if(w<720 || h<600) glutReshapeWindow(width,height);
    glutPostRedisplay();
}
inline void init(int argc,char** argv,const char* title) {
    for(int i=1;i<argc;++i) {
        std::string arg=argv[i];
        if(arg=="--check") checking=true;
        else if(arg=="--capture" && i+1<argc) capturePath=argv[++i];
        else if(arg=="--portrait") { width=760;height=1000; }
    }
    int glutArgc=1;
    glutInit(&glutArgc,argv);
    glutInitDisplayMode(GLUT_SINGLE|GLUT_RGB);
    glutInitWindowSize(width,height); glutCreateWindow(title);
    glClearColor(1,1,1,1);
    glutReshapeFunc(reshape);
}
inline bool quit(unsigned char k) {
    if(k==27 || k=='q') std::exit(0);
    return false;
}
} // namespace ui

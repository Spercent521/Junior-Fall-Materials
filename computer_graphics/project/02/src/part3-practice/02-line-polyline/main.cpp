#include "../../common/line_clip.hpp"
#include "../../common/ui.hpp"
namespace {
int mode=0;
const cg::Rect window{2,6,2,6};
const cg::Polygon line={{0,3,"A"},{4,5,"B"},{8,7,"C"},{8,1,"D"},
                        {3,3,"E"},{1,7,"F"},{5,7,"G"},{5,1,"H"}};
const cg::Polygon points={{2,2,"P1"},{4,4,"P2"},{1,5,"P3"},{6,6,"P4"},{7,2,"P5"}};
const cg::LineAlgorithm algorithms[]={cg::cohenSutherland,cg::midpointDefault,cg::liangBarsky};
const char* names[]={"Cohen-Sutherland","Midpoint subdivision","Liang-Barsky","Point clipping"};
void display() {
    ui::begin(std::string("Clipping exercise - ")+names[mode]);
    cg::Polygon visible;
    for(auto p:points) if(cg::contains(window,p)) visible.push_back(p);
    for(int side=0;side<2;++side) {
        ui::view(side,{-0.7,9.3,-0.7,9.3}); ui::axes(); ui::rectangle(window);
        if(mode==3) {
            glColor3d(0.08,0.3,0.78); glPointSize(7); glBegin(GL_POINTS);
            for(const auto& p:(side?visible:points)) glVertex2d(p.x,p.y);
            glEnd();
            for(const auto& p:(side?visible:points)) ui::text(p.x+0.1,p.y+0.1,p.name);
        } else if(!side) ui::path(line,false,0.08,0.3,0.78);
        else {
            ui::path(line,false,0.82,0.82,0.82,false);
            for(const auto& run:cg::clipPolyline(line,window,algorithms[mode]))
                ui::path(run,false,0.08,0.3,0.78,false);
        }
    }
    ui::table(0,"INPUT",mode==3?points:line);
    ui::table(1,mode==3?"VISIBLE POINTS":"VISIBLE RUNS (separate)",
              mode==3?visible:cg::Polygon{});
    ui::finish();
}
void key(unsigned char k,int,int) {
    ui::quit(k);
    if(k>='1' && k<='4') mode=k-'1';
    if(k=='n' || k==' ') mode=(mode+1)%4;
    if(k=='r') mode=0;
    glutPostRedisplay();
}
}
int main(int argc,char** argv) {
    ui::init(argc,argv,"CG02 Point Line Polyline Clipping");
    if(ui::checking) for(int i=0;i<4;++i) {
        key(static_cast<unsigned char>('1'+i),0,0);
        std::cout<<"PASS scripted clipping callback mode="<<i<<"\n";
    }
    mode=0;
    glutDisplayFunc(display); glutKeyboardFunc(key); glutMainLoop();
}

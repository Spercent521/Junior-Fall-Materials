#include "../../common/ui.hpp"
#include <array>
namespace {
int mode=0;
const cg::Point pivot{4,4,"F"};
const cg::Polygon shape={{2,2,"A"},{5,2,"B"},{4,5,"C"}};
const std::array<const char*,10> names={"Translation","Scale","Rotation","Reflect about X",
    "Reflect about Y","Reflect about origin","Shear","Rotate about F",
    "Reflect about direction y=x","World to local frame"};
cg::Mat3 matrix() {
    switch(mode) {
        case 0: return cg::translate(2,1);
        case 1: return cg::scale(1.5,0.7);
        case 2: return cg::rotate(cg::pi/4);
        case 3: return cg::scale(1,-1);
        case 4: return cg::scale(-1,1);
        case 5: return cg::scale(-1,-1);
        case 6: return cg::shear(0.5,0);
        case 7: return cg::about(pivot,cg::rotate(cg::pi/2));
        case 8: return cg::along(cg::pi/4,cg::scale(1,-1));
        default: return cg::worldToFrame(pivot,cg::pi/4);
    }
}
void display() {
    const auto out=cg::transformed(shape,matrix());
    ui::begin(std::string("Matrix exercise - ")+names[mode]);
    for(int side=0;side<2;++side) {
        ui::view(side,{-8,10,-8,10}); ui::axes();
        if(side) ui::path(shape,true,0.8,0.8,0.8,false);
        ui::path(side?out:shape,true,0.08,0.3,0.78);
    }
    ui::table(0,"ORIGINAL",shape); ui::table(1,"TRANSFORMED",out); ui::finish();
}
void key(unsigned char k,int,int) {
    ui::quit(k);
    if(k>='0' && k<='9') mode=k-'0';
    if(k=='n' || k==' ') mode=(mode+1)%10;
    if(k=='r') mode=0;
    glutPostRedisplay();
}
}
int main(int argc,char** argv) {
    ui::init(argc,argv,"CG02 Matrix Transform");
    if(ui::checking) for(int i=0;i<10;++i) {
        key(static_cast<unsigned char>('0'+i),0,0);
        for(const auto& p:cg::transformed(shape,matrix()))
            if(!std::isfinite(p.x+p.y)) return 1;
        std::cout<<"PASS scripted transform callback mode="<<i<<"\n";
    }
    glutDisplayFunc(display); glutKeyboardFunc(key); glutMainLoop();
}

#include "../../common/polygon_clip.hpp"
#include "../../common/ui.hpp"
#include <cstring>

namespace {
const cg::Polygon original=cg::assignmentPolygon();
const cg::Rect window=cg::assignmentWindow();
const auto stages=cg::clipStages(original,window);
int selected=0;
void display() {
    const auto& input=selected?stages[selected-1].input:original;
    const auto& output=selected?stages[selected-1].output:stages.back().output;
    ui::begin(selected?"T6.15 - Stage "+std::to_string(selected)+": "+
              cg::boundaryName(stages[selected-1].boundary):"T6.15 - Original / final");
    for(int side=0;side<2;++side) {
        ui::view(side,{-0.7,9.3,-0.7,9.3}); ui::axes(); ui::rectangle(window);
        if(side) ui::path(input,true,0.78,0.78,0.78,false);
        ui::path(side?output:input,true,0.08,0.30,0.78);
        if(selected) {
            auto b=stages[selected-1].boundary;
            cg::Polygon line;
            if(b==cg::Boundary::Left || b==cg::Boundary::Right) {
                double x=b==cg::Boundary::Left?2:6; line={{x,0,""},{x,9,""}};
            } else {
                double y=b==cg::Boundary::Bottom?2:6; line={{0,y,""},{9,y,""}};
            }
            ui::path(line,false,0.8,0.15,0.12,false);
        }
    }
    ui::table(0,"INPUT (ordered, closed)",input);
    ui::table(1,"OUTPUT (ordered, closed)",output);
    ui::finish();
}
void key(unsigned char k,int,int) {
    ui::quit(k);
    if(k>='0' && k<='4') selected=k-'0';
    if(k=='n' || k==' ') selected=(selected+1)%5;
    if(k=='p') selected=(selected+4)%5;
    if(k=='r') selected=0;
    glutPostRedisplay();
}
}
int main(int argc,char** argv) {
    for(int i=1;i<argc;++i) {
        if(std::strcmp(argv[i],"--trace")==0) {
            cg::printStages(std::cout,original,window); return 0;
        }
        if(std::strcmp(argv[i],"--stage")==0 && i+1<argc) {
            selected=std::atoi(argv[++i]);
            if(selected<0 || selected>4) return 2;
        }
    }
    ui::init(argc,argv,"CG02 T6.15 - Sutherland-Hodgman");
    glutDisplayFunc(display); glutKeyboardFunc(key);
    glutMainLoop();
}

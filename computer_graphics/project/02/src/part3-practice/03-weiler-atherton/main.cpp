#include "../../common/weiler_atherton.hpp"
#include "../../common/ui.hpp"
namespace {
bool splitExample=true;
const cg::Rect window{2,6,3,6};
// The connecting base lies below the window, yielding two disjoint visible pieces.
const cg::Polygon u={{1,1,"A"},{7,1,"B"},{7,7,"C"},{5,7,"D"},
                     {5,2,"E"},{3,2,"F"},{3,7,"G"},{1,7,"H"}};
void display() {
    auto input=splitExample?u:cg::Polygon{{3,4,"A"},{5,4,"B"},{5,5,"C"},{3,5,"D"}};
    const auto output=cg::weilerAtherton(input,window);
    ui::begin("Weiler-Atherton attempt - "+std::to_string(output.size())+" output contours");
    for(int side=0;side<2;++side) {
        ui::view(side,{-0.7,9.3,-0.7,9.3}); ui::axes(); ui::rectangle(window);
        if(!side) ui::path(input,true,0.08,0.3,0.78);
        else for(const auto& p:output) ui::path(p,true,0.08,0.3,0.78,false);
    }
    ui::table(0,"INPUT (simple polygon)",input);
    ui::table(1,"OUTPUT contours: "+std::to_string(output.size()),{});
    ui::finish();
}
void key(unsigned char k,int,int) {
    ui::quit(k); if(k=='n' || k==' ') splitExample=!splitExample;
    if(k=='r') splitExample=true; glutPostRedisplay();
}
}
int main(int argc,char** argv) {
    ui::init(argc,argv,"CG02 Weiler-Atherton Attempt");
    glutDisplayFunc(display); glutKeyboardFunc(key); glutMainLoop();
}

#include "../../common/ui.hpp"
namespace {
bool alternate=false;
const cg::Polygon shape={{1,1,"A"},{3,1,"B"},{2,3,"C"}};
const cg::Mat3 expected=cg::translate(3,2)*cg::rotate(cg::pi/6)*cg::scale(0.8,1.2);
void display() {
    ui::begin("OpenGL API cross-check - modelview stack / window to viewport");
    const auto out=cg::transformed(shape,expected);
    bool matrixOK=true;
    for(int side=0;side<2;++side) {
        ui::view(side,alternate?cg::Rect{-2,12,-2,12}:cg::Rect{0,10,0,10});
        ui::axes();
        if(!side) ui::path(out,true,0.08,0.3,0.78);
        else {
            glPushMatrix();
            glTranslated(3,2,0); glRotated(30,0,0,1); glScaled(0.8,1.2,1);
            GLdouble mat[16]; glGetDoublev(GL_MODELVIEW_MATRIX,mat);
            for(const auto& p:shape) {
                auto q=expected(p);
                matrixOK &= std::abs(mat[0]*p.x+mat[4]*p.y+mat[12]-q.x)<1e-6;
                matrixOK &= std::abs(mat[1]*p.x+mat[5]*p.y+mat[13]-q.y)<1e-6;
            }
            ui::path(shape,true,0.08,0.3,0.78,false);
            glPopMatrix();
            GLdouble identity[16]; glGetDoublev(GL_MODELVIEW_MATRIX,identity);
            for(int i=0;i<16;++i) matrixOK &= std::abs(identity[i]-(i%5==0?1:0))<1e-8;
            glPushMatrix(); glMultMatrixd(mat);
            GLdouble reapplied[16]; glGetDoublev(GL_MODELVIEW_MATRIX,reapplied);
            for(int i=0;i<16;++i) matrixOK &= std::abs(reapplied[i]-mat[i])<1e-6;
            glPopMatrix();
        }
    }
    if(ui::checking && !matrixOK) { std::cerr<<"FAIL OpenGL modelview comparison\n"; std::exit(1); }
    if(ui::checking) std::cout<<"PASS OpenGL column-major matrix, stack restore, glMultMatrixd\n";
    ui::table(0,"CPU MATRIX",out); ui::table(1,"OPENGL MATRIX",out); ui::finish();
}
void key(unsigned char k,int,int) {
    ui::quit(k); if(k=='v') alternate=!alternate;
    if(k=='r') alternate=false; glutPostRedisplay();
}
}
int main(int argc,char** argv) {
    ui::init(argc,argv,"CG02 OpenGL Observation Cross-check");
    glutDisplayFunc(display); glutKeyboardFunc(key); glutMainLoop();
}

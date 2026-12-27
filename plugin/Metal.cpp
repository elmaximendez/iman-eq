#include "Metal.h"
using namespace juce; using namespace juce::gl;

static const char* vert = R"(#version 150
void main(){vec2 v=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(v,0.,1.);})";
static const char* frag = R"(#version 150
uniform sampler2D c;uniform sampler2D nt;uniform vec2 R;uniform float T;uniform float NA;uniform vec4 NR;uniform float FL;uniform float GA;uniform float SC;uniform vec4 CR;out vec4 o;
const int N=768;float A;
float P(float i,int r){return texelFetch(c,ivec2(clamp(int(i),0,N-1),r),0).r;}
// Fila 0: silueta. Filas 1 a 8: la misma curva cada vez más suave, para el relieve de abajo.
// Spline cúbico: con interpolación lineal los reflejos muestran rayitas.
float S(float x,int r){x=clamp(x,0.,1.)*float(N-1);float i=floor(x),t=x-i,u=1.-t;return (P(i-1.,r)*u*u*u+P(i,r)*(3.*t*t*t-6.*t*t+4.)+P(i+1.,r)*(3.*u*u*u-6.*u*u+4.)+P(i+2.,r)*t*t*t)/6.;}
float H(float x){return S(x/A,0);}
float D(vec2 p){float r=1.+clamp((.66-p.y)/.62,0.,1.)*6.999;float i=floor(r);return mix(S(p.x/A,int(i)),S(p.x/A,int(i)+1),r-i)-p.y;}
float F(vec2 p){float d=max(D(p),0.);float b=.76*(1.-exp(-d*19.))+.34*(1.-exp(-d*6.));
 vec2 q=vec2(p.x*2.2,d*4.6);q+=.55*vec2(sin(q.y*1.3+T*.21),sin(q.x*1.7-T*.17));q+=.30*vec2(sin(q.y*2.3-T*.13+1.),sin(q.x*2.1+T*.19));
 float m=sin(q.x+T*.1)*sin(q.y*1.25-T*.22);
 return b*.29+m*.125*smoothstep(0.,.3,d);}
vec3 env(vec3 r){float y=r.y,x=r.x;vec3 k=mix(vec3(.018,.012,.014),vec3(.16,.10,.10),smoothstep(-.5,.7,y));
 k+=vec3(.90,.17,.08)*smoothstep(.62,.80,y)*(1.-.88*smoothstep(.86,.985,y))*.62;
 k+=vec3(1.05,.98,.94)*smoothstep(.36,.45,y)*(1.-smoothstep(.55,.74,y))*(.70+.32*x);
 k+=vec3(1.)*smoothstep(.47,.49,y)*(1.-smoothstep(.52,.54,y))*.35;
 k+=vec3(.46,.41,.43)*smoothstep(-.22,-.42,y)*(1.-smoothstep(-.5,-.85,y))*.55;
 k+=vec3(.78,.25,.15)*smoothstep(.34,.55,x)*(1.-smoothstep(.6,.95,x))*.42;
 k+=vec3(.6,.55,.57)*smoothstep(-.32,-.5,x)*(1.-smoothstep(-.55,-.9,x))*.42;return k;}
// Líneas de frecuencia en escala logarítmica (1, 2, 3... de cada década), con 100, 1 k y 10 k un poco más marcadas.
float grid(vec2 fc){float f=22.*pow(20000./22.,fc.x/R.x),e=pow(10.,floor(log(f)/log(10.))),m=max(1.,floor(f/e+.5));
 float d=abs(log(f/(m*e)))/log(20000./22.)*R.x/SC;float top=(R.y-fc.y)/SC;
 return (1.-smoothstep(.35,1.05,d))*(m<1.5||m>9.5?.17:.08)*smoothstep(50.,120.,top);}
float hash(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
vec3 scene(vec2 fc){vec2 p=fc/R.y;float px=1./R.y;
 // fondo: rojo con luz arriba y la nota impresa detrás del metal
 vec3 bg=mix(vec3(.86,.215,.135),vec3(.925,.285,.19),smoothstep(.35,1.,p.y));
 float d=H(p.x)-p.y;
 bg*=1.-.16*exp(-max(-d,0.)*16.);
 bg*=1.-grid(fc)*GA;
 vec2 nu=(fc/R-NR.xy)/NR.zw;if(all(greaterThan(nu,vec2(0.)))&&all(lessThan(nu,vec2(1.))))bg=mix(bg,vec3(.665,.135,.075),texture(nt,nu).a*NA);
 float sl=(H(p.x+.0015*A)-H(p.x-.0015*A))/(.003*A);float a=smoothstep(-px,px,d/sqrt(1.+sl*sl));
 vec3 k=vec3(0.);
 if(a>0.){float e=2.5*px;float f=F(p);vec2 g=vec2(F(p+vec2(e,0.))-f,F(p+vec2(0.,e))-f)/e;
  vec3 n=normalize(vec3(-g*.40,1.));k=env(reflect(vec3(0.,0.,-1.),n));
  k*=mix(1.,.45,smoothstep(.12,.62,d));k=k/(1.+k*.24);
  k=mix(vec3(.078,.055,.052),k,smoothstep(FL-.035,FL+.13,p.y));}
 return mix(bg,k,a);}
void main(){A=R.x/R.y;vec2 fc=gl_FragCoord.xy;float h=hash(fc),sd=1e4;
 // Ventana flotante: vidrio esmerilado. CR es centro y mitad del tamaño, en píxeles.
 if(CR.z>0.){vec2 q=abs(fc-CR.xy)-CR.zw+16.*SC;sd=length(max(q,0.))+min(max(q.x,q.y),0.)-16.*SC;}
 vec3 z;
 if(sd<0.){z=vec3(0.);for(int i=0;i<10;++i){float r=sqrt((float(i)+.5)/10.)*26.*SC,t=float(i)*2.39996+h*6.2832;z+=scene(fc+r*vec2(cos(t),sin(t)));}
  z=mix(z*.1,vec3(.075,.05,.047),.52);z+=vec3(1.,.9,.86)*smoothstep(-1.6*SC,-.4*SC,sd)*mix(.10,.34,smoothstep(CR.y-CR.w,CR.y+CR.w,fc.y));}
 else{z=scene(fc);if(CR.z>0.)z*=1.-.34*exp(-sd/(16.*SC));}
 z+=(h-.5)/200.;o=vec4(z,1.);})";

void Metal::newOpenGLContextCreated() {
    auto p = std::make_unique<OpenGLShaderProgram>(context);
    if (!p->addVertexShader(vert) || !p->addFragmentShader(frag) || !p->link()) { DBG(p->getLastError()); Logger::writeToLog(p->getLastError()); return; }
    program = std::move(p);
    context.extensions.glGenVertexArrays(1, &vao);
    glGenTextures(1, &curveTex); glBindTexture(GL_TEXTURE_2D, curveTex);
    for (auto q : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER }) glTexParameteri(GL_TEXTURE_2D, q, (GLint) GL_NEAREST);
    for (auto q : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T }) glTexParameteri(GL_TEXTURE_2D, q, (GLint) GL_CLAMP_TO_EDGE);
    { const ScopedLock l(lock); next.noteChanged = next.note.isValid(); }
    ready = true;
}
void Metal::renderOpenGL() {
    if (program == nullptr) return;
    { const ScopedLock l(lock); now = next; next.noteChanged = false; }
    const double s = context.getRenderingScale(); const int w = roundToInt(width * s), h = roundToInt(height * s);
    glViewport(0, 0, w, h); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST);
    context.extensions.glActiveTexture(GL_TEXTURE1);
    if (now.noteChanged) { note.loadImage(now.note); }
    if (note.getTextureID() != 0) note.bind();
    context.extensions.glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, curveTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, kPts, kRows, 0, GL_RED, GL_FLOAT, now.curve.data());
    program->use(); program->setUniform("c", 0); program->setUniform("nt", 1);
    program->setUniform("R", (float) w, (float) h); program->setUniform("T", now.time); program->setUniform("FL", now.floor); program->setUniform("GA", now.grid); program->setUniform("SC", (float) s); { const auto& g = now.glass; const float k = (float) s; program->setUniform("CR", g.getCentreX() * k, (float) h - g.getCentreY() * k, g.getWidth() * .5f * k, g.getHeight() * .5f * k); }
    program->setUniform("NA", note.getTextureID() != 0 ? now.noteAlpha : 0.f);
    const auto& a = now.noteArea; program->setUniform("NR", a.getX() / (float) width, 1.f - a.getBottom() / (float) height, jmax(1.f, a.getWidth()) / (float) width, jmax(1.f, a.getHeight()) / (float) height);
    context.extensions.glBindVertexArray(vao); glDrawArrays(GL_TRIANGLES, 0, 3); context.extensions.glBindVertexArray(0);
    context.extensions.glUseProgram(0); glBindTexture(GL_TEXTURE_2D, 0);
}
void Metal::openGLContextClosing() {
    ready = false; program.reset(); note.release();
    if (curveTex != 0) glDeleteTextures(1, &curveTex);
    if (vao != 0) context.extensions.glDeleteVertexArrays(1, &vao);
    curveTex = vao = 0;
}

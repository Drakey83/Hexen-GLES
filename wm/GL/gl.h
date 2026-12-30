/* Desktop OpenGL calls used by HHexen, carried out by the X50v/X51v's own
   fixed-point OpenGL ES 1.0 library (libGLES_CL.dll). See glfix.c. */
#ifndef HX_GL_H
#define HX_GL_H
typedef unsigned int GLenum, GLuint, GLbitfield; typedef int GLint, GLsizei, GLfixed;
typedef unsigned char GLubyte, GLboolean; typedef float GLfloat, GLclampf; typedef double GLdouble; typedef void GLvoid;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_LINES 1
#define GL_LINE_LOOP 2
#define GL_LINE_STRIP 3
#define GL_TRIANGLES 4
#define GL_TRIANGLE_STRIP 5
#define GL_TRIANGLE_FAN 6
#define GL_QUADS 7
#define GL_QUAD_STRIP 8
#define GL_POLYGON 9
#define GL_ZERO 0
#define GL_ONE 1
#define GL_LESS 0x201
#define GL_LEQUAL 0x203
#define GL_GREATER 0x204
#define GL_ALWAYS 0x207
#define GL_SRC_COLOR 0x300
#define GL_ONE_MINUS_SRC_COLOR 0x301
#define GL_SRC_ALPHA 0x302
#define GL_ONE_MINUS_SRC_ALPHA 0x303
#define GL_DST_COLOR 0x306
#define GL_ONE_MINUS_DST_COLOR 0x307
#define GL_FRONT 0x404
#define GL_BACK 0x405
#define GL_CW 0x900
#define GL_CCW 0x901
#define GL_CULL_FACE 0xB44
#define GL_FOG 0xB60
#define GL_FOG_DENSITY 0xB62
#define GL_FOG_START 0xB63
#define GL_FOG_END 0xB64
#define GL_FOG_MODE 0xB65
#define GL_FOG_COLOR 0xB66
#define GL_DEPTH_TEST 0xB71
#define GL_ALPHA_TEST 0xBC0
#define GL_BLEND 0xBE2
#define GL_SCISSOR_TEST 0xC11
#define GL_POLYGON_SMOOTH_HINT 0xC53
#define GL_MAX_TEXTURE_SIZE 0xD33
#define GL_TEXTURE_2D 0xDE1
#define GL_NICEST 0x1102
#define GL_UNSIGNED_BYTE 0x1401
#define GL_FIXED 0x140C
#define GL_TEXTURE 0x1702
#define GL_MODELVIEW 0x1700
#define GL_PROJECTION 0x1701
#define GL_ALPHA 0x1906
#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_LUMINANCE 0x1909
#define GL_LINE 0x1B01
#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_NEAREST_MIPMAP_NEAREST 0x2700
#define GL_LINEAR_MIPMAP_NEAREST 0x2701
#define GL_NEAREST_MIPMAP_LINEAR 0x2702
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_CLAMP 0x2900
#define GL_REPEAT 0x2901
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_DEPTH_BUFFER_BIT 0x100
#define GL_VIEWPORT_BIT 0x800
#define GL_ENABLE_BIT 0x2000
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_SCISSOR_BIT 0x80000
#define GL_LINEAR_FOG GL_LINEAR
#ifndef HX_GLFIX_INTERNAL
#define G(n) hx_##n
#define glBegin G(Begin)
#define glEnd G(End)
#define glVertex3f G(Vertex3f)
#define glVertex2f(x,y) G(Vertex3f)(x,y,0)
#define glVertex2i(x,y) G(Vertex3f)((float)(x),(float)(y),0)
#define glTexCoord2f G(TexCoord2f)
#define glColor4f G(Color4f)
#define glColor3f(r,g,b) G(Color4f)(r,g,b,1)
#define glColor3fv(v) G(Color4f)((v)[0],(v)[1],(v)[2],1)
#define glBindTexture G(BindTexture)
#define glPopMatrix G(PopMatrix)
#define glEnable(c) G(Enable)(c,1)
#define glDisable(c) G(Enable)(c,0)
#define glPushAttrib G(PushAttrib)
#define glPopAttrib G(PopAttrib)
#define glDepthMask G(DepthMask)
#define glBlendFunc G(BlendFunc)
#define glMatrixMode G(MatrixMode)
#define glLoadIdentity G(LoadIdentity)
#define glTranslatef G(Translatef)
#define glRotatef G(Rotatef)
#define glScalef G(Scalef)
#define glOrtho G(Ortho)
#define gluPerspective G(Perspective)
#define glViewport G(Viewport)
#define glScissor G(Scissor)
#define glTexImage2D G(TexImage2D)
#define gluBuild2DMipmaps G(Build2DMipmaps)
#define glTexParameteri G(TexParameteri)
#define glAlphaFunc G(AlphaFunc)
#define glLineWidth G(LineWidth)
#define glFogi G(Fogi)
#define glFogfv G(Fogfv)
#define glReadPixels(...) ((void)0)
#endif
void hx_Begin(GLenum);void hx_End(void);void hx_Vertex3f(float,float,float);void hx_TexCoord2f(float,float);void hx_Color4f(float,float,float,float);
void hx_Enable(GLenum,int);void hx_PushAttrib(GLbitfield);void hx_PopAttrib(void);void hx_DepthMask(int);void hx_BlendFunc(GLenum,GLenum);
void hx_MatrixMode(GLenum);void hx_LoadIdentity(void);void hx_Translatef(float,float,float);void hx_Rotatef(float,float,float,float);void hx_Scalef(float,float,float);
void hx_Ortho(double,double,double,double,double,double);void hx_Perspective(double,double,double,double);
void hx_Viewport(int,int,int,int);void hx_Scissor(int,int,int,int);
void hx_TexImage2D(GLenum,int,int,int,int,int,GLenum,GLenum,const void*);int hx_Build2DMipmaps(GLenum,int,int,int,GLenum,GLenum,const void*);
void hx_TexParameteri(GLenum,GLenum,int);void hx_AlphaFunc(GLenum,float);void hx_LineWidth(float);void hx_Fogi(GLenum,int);void hx_Fogfv(GLenum,const float*);
/* taken from the library as they are */
void hx_GenTextures(GLsizei,GLuint*);void hx_DeleteTextures(GLsizei,const GLuint*);	/* glfix.c: knows which there are */
#ifndef HX_GLFIX_INTERNAL
#define glGenTextures hx_GenTextures
#define glDeleteTextures hx_DeleteTextures
#endif
void glBindTexture(GLenum,GLuint);void glGenTextures(GLsizei,GLuint*);void glDeleteTextures(GLsizei,const GLuint*);
void glDepthFunc(GLenum);void glCullFace(GLenum);void glFrontFace(GLenum);void glHint(GLenum,GLenum);void glClear(GLbitfield);
void glColorMask(GLboolean,GLboolean,GLboolean,GLboolean);void glPushMatrix(void);void glPopMatrix(void);
void glGetIntegerv(GLenum,GLint*);const GLubyte *glGetString(GLenum);GLenum glGetError(void);
#endif

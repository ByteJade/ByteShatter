#include "wrapper.h"
#include <string.h>
#include <stdio.h>

WRAP_FUNC(glTranslated)
WRAP_FUNC(glNormal3f)
WRAP_FUNC(glBegin)
WRAP_FUNC(glEnd)
WRAP_FUNC(glEnable)
WRAP_FUNC(glMatrixMode)
WRAP_FUNC(glClear)
WRAP_FUNC(glGenLists)
WRAP_FUNC(glLoadIdentity)
WRAP_FUNC(glShadeModel)
WRAP_FUNC(glDrawBuffer)
WRAP_FUNC(glFrustum)
WRAP_FUNC(glTranslatef)
WRAP_FUNC(glNewList)
WRAP_FUNC(glEndList)
WRAP_FUNC(glMaterialfv)
WRAP_FUNC(glRotatef)
WRAP_FUNC(glLightfv)
WRAP_FUNC(glVertex3f)
WRAP_FUNC(glPushMatrix)
WRAP_FUNC(glGetString)
WRAP_FUNC(glCallList)
WRAP_FUNC(glPopMatrix)
WRAP_FUNC(glViewport)
WRAP_FUNC(glDeleteLists)
WRAP_FUNC(glAccum)
WRAP_FUNC(glAlphaFunc)
WRAP_MED_FUNC(glBitmap)
WRAP_FUNC(glBlendFunc)
WRAP_FUNC(glCallLists)
WRAP_FUNC(glClearAccum)
WRAP_FUNC(glClearColor)
WRAP_FUNC(glClearDepth)
WRAP_FUNC(glClearIndex)
WRAP_FUNC(glClearStencil)
WRAP_FUNC(glClipPlane)
WRAP_FUNC(glColor3b)
WRAP_FUNC(glColor3bv)
WRAP_FUNC(glColor3d)
WRAP_FUNC(glColor3dv)
WRAP_FUNC(glColor3f)
WRAP_FUNC(glColor3fv)
WRAP_FUNC(glColor3i)
WRAP_FUNC(glColor3iv)
WRAP_FUNC(glColor3s)
WRAP_FUNC(glColor3sv)
WRAP_FUNC(glColor3ub)
WRAP_FUNC(glColor3ubv)
WRAP_FUNC(glColor3ui)
WRAP_FUNC(glColor3uiv)
WRAP_FUNC(glColor3us)
WRAP_FUNC(glColor3usv)
WRAP_FUNC(glColor4b)
WRAP_FUNC(glColor4bv)
WRAP_FUNC(glColor4d)
WRAP_FUNC(glColor4dv)
WRAP_FUNC(glColor4f)
WRAP_FUNC(glColor4fv)
WRAP_FUNC(glColor4i)
WRAP_FUNC(glColor4iv)
WRAP_FUNC(glColor4s)
WRAP_FUNC(glColor4sv)
WRAP_FUNC(glColor4ub)
WRAP_FUNC(glColor4ubv)
WRAP_FUNC(glColor4ui)
WRAP_FUNC(glColor4uiv)
WRAP_FUNC(glColor4us)
WRAP_FUNC(glColor4usv)
WRAP_FUNC(glColorMask)
WRAP_FUNC(glColorMaterial)
WRAP_FUNC(glCopyPixels)
WRAP_FUNC(glCullFace)
WRAP_FUNC(glDepthFunc)
WRAP_FUNC(glDepthMask)
WRAP_FUNC(glDepthRange)
WRAP_FUNC(glDisable)
WRAP_FUNC(glDrawPixels)
WRAP_FUNC(glEdgeFlag)
WRAP_FUNC(glEdgeFlagv)
WRAP_FUNC(glEvalCoord1d)
WRAP_FUNC(glEvalCoord1dv)
WRAP_FUNC(glEvalCoord1f)
WRAP_FUNC(glEvalCoord1fv)
WRAP_FUNC(glEvalCoord2d)
WRAP_FUNC(glEvalCoord2dv)
WRAP_FUNC(glEvalCoord2f)
WRAP_FUNC(glEvalCoord2fv)
WRAP_FUNC(glEvalMesh1)
WRAP_FUNC(glEvalMesh2)
WRAP_FUNC(glEvalPoint1)
WRAP_FUNC(glEvalPoint2)
WRAP_FUNC(glFeedbackBuffer)
WRAP_FUNC(glFinish)
WRAP_FUNC(glFlush)
WRAP_FUNC(glFogf)
WRAP_FUNC(glFogfv)
WRAP_FUNC(glFogi)
WRAP_FUNC(glFogiv)
WRAP_FUNC(glFrontFace)
WRAP_FUNC(glGetBooleanv)
WRAP_FUNC(glGetClipPlane)
WRAP_FUNC(glGetDoublev)
WRAP_FUNC(glGetError)
WRAP_FUNC(glGetFloatv)
WRAP_FUNC(glGetIntegerv)
WRAP_FUNC(glCreateProgram)
WRAP_FUNC(glCreateShader)
WRAP_FUNC(glCompileShader)
WRAP_FUNC(glDeleteProgram)
WRAP_FUNC(glDeleteShader)
WRAP_FUNC(glDetachShader)
WRAP_FUNC(glBindFramebufferEXT)
WRAP_FUNC(glBindRenderbufferEXT)
WRAP_FUNC(glCheckFramebufferStatusEXT)
WRAP_FUNC(glDeleteFramebuffersEXT)
WRAP_FUNC(glDeleteRenderbuffersEXT)
WRAP_FUNC(glFramebufferRenderbufferEXT)
WRAP_FUNC(glFramebufferTexture1DEXT)
WRAP_FUNC(glFramebufferTexture2DEXT)
WRAP_FUNC(glFramebufferTexture3DEXT)
WRAP_FUNC(glGenFramebuffersEXT)
WRAP_FUNC(glGenRenderbuffersEXT)
WRAP_FUNC(glGenerateMipmapEXT)
WRAP_FUNC(glGetFramebufferAttachmentParameterivEXT)
WRAP_FUNC(glGetRenderbufferParameterivEXT)
WRAP_FUNC(glIsFramebufferEXT)
WRAP_FUNC(glIsRenderbufferEXT)
WRAP_FUNC(glRenderbufferStorageEXT)

WRAP_FUNC(glMapBuffer)
WRAP_FUNC(glXMakeCurrent)
WRAP_FUNC(glXDestroyContext)
WRAP_FUNC(glXCreateContext)
WRAP_FUNC(glXQueryDrawable)
WRAP_FUNC(glXSwapBuffers)
WRAP_FUNC(glXChooseVisual)
WRAP_FUNC(glXQueryExtensionsString)
WRAP_FUNC(glXGetFBConfigs)
WRAP_FUNC(glXQueryVersion)
WRAP_FUNC(glXCopyContext)
WRAP_FUNC(glXCreateGLXPixmap)
WRAP_FUNC(glXDestroyGLXPixmap)
WRAP_FUNC(glXGetConfig)
WRAP_FUNC(glXGetCurrentContext)
WRAP_FUNC(glXGetCurrentDrawable)
WRAP_FUNC(glXIsDirect)
WRAP_FUNC(glXQueryExtension)
WRAP_FUNC(glXUseXFont)
WRAP_FUNC(glXWaitGL)
WRAP_FUNC(glXWaitX)
WRAP_FUNC(glXGetClientString)
WRAP_FUNC(glXQueryServerString)
WRAP_FUNC(glXGetCurrentDisplay)
WRAP_FUNC(glXChooseFBConfig)
WRAP_FUNC(glXCreateNewContext)
WRAP_FUNC(glXCreatePbuffer)
WRAP_FUNC(glXCreatePixmap)
WRAP_FUNC(glXCreateWindow)
WRAP_FUNC(glXDestroyPbuffer)
WRAP_FUNC(glXDestroyPixmap)
WRAP_FUNC(glXDestroyWindow)
WRAP_FUNC(glXGetCurrentReadDrawable)
WRAP_FUNC(glXGetFBConfigAttrib)
WRAP_FUNC(glXGetSelectedEvent)
WRAP_FUNC(glXGetVisualFromFBConfig)
WRAP_FUNC(glXMakeContextCurrent)
WRAP_FUNC(glXQueryContext)
WRAP_FUNC(glXSelectEvent)

typedef struct {
    const char* name;
    void* adderss;
} Function;

void* my_glXGetProcAddressARB(const char* name);
void my_glXGetProcAddress(const char* name);

Function GLX_functions[] = {
    "glXMakeCurrent", my_glXMakeCurrent,
    "glXDestroyContext", my_glXDestroyContext,
    "glXCreateContext", my_glXCreateContext,
    "glXQueryDrawable", my_glXQueryDrawable,
    "glXSwapBuffers", my_glXSwapBuffers,
    "glXChooseVisual", my_glXChooseVisual,
    "glXQueryExtensionsString", my_glXQueryExtensionsString,
    "glXGetFBConfigs", my_glXGetFBConfigs,
    "glXQueryVersion", my_glXQueryVersion,
    "glXCopyContext", my_glXCopyContext,
    "glXCreateGLXPixmap", my_glXCreateGLXPixmap,
    "glXDestroyGLXPixmap", my_glXDestroyGLXPixmap,
    "glXGetConfig", my_glXGetConfig,
    "glXGetCurrentContext", my_glXGetCurrentContext,
    "glXGetCurrentDrawable", my_glXGetCurrentDrawable,
    "glXIsDirect", my_glXIsDirect,
    "glXQueryExtension", my_glXQueryExtension,
    "glXUseXFont", my_glXUseXFont,
    "glXWaitGL", my_glXWaitGL,
    "glXWaitX", my_glXWaitX,
    "glXGetClientString", my_glXGetClientString,
    "glXQueryServerString", my_glXQueryServerString,
    "glXGetCurrentDisplay", my_glXGetCurrentDisplay,
    "glXChooseFBConfig", my_glXChooseFBConfig,
    "glXCreateNewContext", my_glXCreateNewContext,
    "glXCreatePbuffer", my_glXCreatePbuffer,
    "glXCreatePixmap", my_glXCreatePixmap,
    "glXCreateWindow", my_glXCreateWindow,
    "glXDestroyPbuffer", my_glXDestroyPbuffer,
    "glXDestroyPixmap", my_glXDestroyPixmap,
    "glXDestroyWindow", my_glXDestroyWindow,
    "glXGetCurrentReadDrawable", my_glXGetCurrentReadDrawable,
    "glXGetFBConfigAttrib", my_glXGetFBConfigAttrib,
    "glXGetSelectedEvent", my_glXGetSelectedEvent,
    "glXGetVisualFromFBConfig", my_glXGetVisualFromFBConfig,
    "glXMakeContextCurrent", my_glXMakeContextCurrent,
    "glXQueryContext", my_glXQueryContext,
    "glXSelectEvent", my_glXSelectEvent,
    "glXGetProcAddressARB", my_glXGetProcAddressARB,
    "glXGetProcAddress", my_glXGetProcAddress,
};

void* my_glXGetProcAddressARB(const char* name) {
    void* ret = NULL;
    const size_t end = sizeof(GLX_functions) / sizeof(Function);
    for (size_t addr = 0; addr < end; addr++) {
        Function func = GLX_functions[addr];
        if (strcmp(name, func.name) == 0) {
            ret = func.adderss;
            break;
        }
    }
    if (!ret) printf("No such function: %s\n", name);
    WRAPPED_RET(ret);
    return ret;
}
void my_glXGetProcAddress(const char* name) {
    void* ret = my_glXGetProcAddressARB(name);
    WRAPPED_RET(ret);
}
//OpenGL has different headers across different platforms - this header adjusts acourdingly
//When you need to use openGL, include this header.
//跨平台 OpenGL 初始化/工具封装。
#ifndef OS_GL_WRAPPER_H
#define OS_GL_WRAPPER_H

    #ifdef Q_OS_LINUX
        #include <GL/gl.h>
        #include <GL/glu.h>
    #endif
    #ifdef Q_OS_MACX
        #include <OpenGL/gl.h>
        #include <OpenGL/glu.h>
    #endif
    #ifdef Q_OS_WIN
        #include <GL/gl.h>
        #include <GL/glu.h>
    #endif



#endif // OS_GL_WRAPPER_H

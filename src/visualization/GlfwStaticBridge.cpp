// Совместимость статических библиотек raylib и GLFW из MSYS2 UCRT64.
// В данной сборке raylib ожидает таблицу импортов GLFW даже при статической линковке.
#if defined(_WIN32) && defined(RAYLIB_STATIC_GLFW_BRIDGE)
#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
extern "C" {
decltype(&glfwCreateStandardCursor) __imp_glfwCreateStandardCursor = &glfwCreateStandardCursor;
decltype(&glfwCreateWindow) __imp_glfwCreateWindow = &glfwCreateWindow;
decltype(&glfwDefaultWindowHints) __imp_glfwDefaultWindowHints = &glfwDefaultWindowHints;
decltype(&glfwDestroyWindow) __imp_glfwDestroyWindow = &glfwDestroyWindow;
decltype(&glfwFocusWindow) __imp_glfwFocusWindow = &glfwFocusWindow;
decltype(&glfwGetClipboardString) __imp_glfwGetClipboardString = &glfwGetClipboardString;
decltype(&glfwGetError) __imp_glfwGetError = &glfwGetError;
decltype(&glfwGetFramebufferSize) __imp_glfwGetFramebufferSize = &glfwGetFramebufferSize;
decltype(&glfwGetGamepadState) __imp_glfwGetGamepadState = &glfwGetGamepadState;
decltype(&glfwGetJoystickName) __imp_glfwGetJoystickName = &glfwGetJoystickName;
decltype(&glfwGetKeyName) __imp_glfwGetKeyName = &glfwGetKeyName;
decltype(&glfwGetKeyScancode) __imp_glfwGetKeyScancode = &glfwGetKeyScancode;
decltype(&glfwGetMonitorName) __imp_glfwGetMonitorName = &glfwGetMonitorName;
decltype(&glfwGetMonitorPhysicalSize) __imp_glfwGetMonitorPhysicalSize = &glfwGetMonitorPhysicalSize;
decltype(&glfwGetMonitorPos) __imp_glfwGetMonitorPos = &glfwGetMonitorPos;
decltype(&glfwGetMonitors) __imp_glfwGetMonitors = &glfwGetMonitors;
decltype(&glfwGetMonitorWorkarea) __imp_glfwGetMonitorWorkarea = &glfwGetMonitorWorkarea;
decltype(&glfwGetPlatform) __imp_glfwGetPlatform = &glfwGetPlatform;
decltype(&glfwGetPrimaryMonitor) __imp_glfwGetPrimaryMonitor = &glfwGetPrimaryMonitor;
decltype(&glfwGetProcAddress) __imp_glfwGetProcAddress = &glfwGetProcAddress;
decltype(&glfwGetTime) __imp_glfwGetTime = &glfwGetTime;
decltype(&glfwGetVideoMode) __imp_glfwGetVideoMode = &glfwGetVideoMode;
decltype(&glfwGetVideoModes) __imp_glfwGetVideoModes = &glfwGetVideoModes;
decltype(&glfwGetWin32Window) __imp_glfwGetWin32Window = &glfwGetWin32Window;
decltype(&glfwGetWindowAttrib) __imp_glfwGetWindowAttrib = &glfwGetWindowAttrib;
decltype(&glfwGetWindowContentScale) __imp_glfwGetWindowContentScale = &glfwGetWindowContentScale;
decltype(&glfwGetWindowMonitor) __imp_glfwGetWindowMonitor = &glfwGetWindowMonitor;
decltype(&glfwGetWindowPos) __imp_glfwGetWindowPos = &glfwGetWindowPos;
decltype(&glfwHideWindow) __imp_glfwHideWindow = &glfwHideWindow;
decltype(&glfwIconifyWindow) __imp_glfwIconifyWindow = &glfwIconifyWindow;
decltype(&glfwInit) __imp_glfwInit = &glfwInit;
decltype(&glfwJoystickPresent) __imp_glfwJoystickPresent = &glfwJoystickPresent;
decltype(&glfwMakeContextCurrent) __imp_glfwMakeContextCurrent = &glfwMakeContextCurrent;
decltype(&glfwMaximizeWindow) __imp_glfwMaximizeWindow = &glfwMaximizeWindow;
decltype(&glfwPollEvents) __imp_glfwPollEvents = &glfwPollEvents;
decltype(&glfwRawMouseMotionSupported) __imp_glfwRawMouseMotionSupported = &glfwRawMouseMotionSupported;
decltype(&glfwRestoreWindow) __imp_glfwRestoreWindow = &glfwRestoreWindow;
decltype(&glfwSetCharCallback) __imp_glfwSetCharCallback = &glfwSetCharCallback;
decltype(&glfwSetClipboardString) __imp_glfwSetClipboardString = &glfwSetClipboardString;
decltype(&glfwSetCursor) __imp_glfwSetCursor = &glfwSetCursor;
decltype(&glfwSetCursorEnterCallback) __imp_glfwSetCursorEnterCallback = &glfwSetCursorEnterCallback;
decltype(&glfwSetCursorPos) __imp_glfwSetCursorPos = &glfwSetCursorPos;
decltype(&glfwSetCursorPosCallback) __imp_glfwSetCursorPosCallback = &glfwSetCursorPosCallback;
decltype(&glfwSetDropCallback) __imp_glfwSetDropCallback = &glfwSetDropCallback;
decltype(&glfwSetErrorCallback) __imp_glfwSetErrorCallback = &glfwSetErrorCallback;
decltype(&glfwSetInputMode) __imp_glfwSetInputMode = &glfwSetInputMode;
decltype(&glfwSetJoystickCallback) __imp_glfwSetJoystickCallback = &glfwSetJoystickCallback;
decltype(&glfwSetKeyCallback) __imp_glfwSetKeyCallback = &glfwSetKeyCallback;
decltype(&glfwSetMouseButtonCallback) __imp_glfwSetMouseButtonCallback = &glfwSetMouseButtonCallback;
decltype(&glfwSetScrollCallback) __imp_glfwSetScrollCallback = &glfwSetScrollCallback;
decltype(&glfwSetWindowAttrib) __imp_glfwSetWindowAttrib = &glfwSetWindowAttrib;
decltype(&glfwSetWindowContentScaleCallback) __imp_glfwSetWindowContentScaleCallback = &glfwSetWindowContentScaleCallback;
decltype(&glfwSetWindowFocusCallback) __imp_glfwSetWindowFocusCallback = &glfwSetWindowFocusCallback;
decltype(&glfwSetWindowIcon) __imp_glfwSetWindowIcon = &glfwSetWindowIcon;
decltype(&glfwSetWindowIconifyCallback) __imp_glfwSetWindowIconifyCallback = &glfwSetWindowIconifyCallback;
decltype(&glfwSetWindowMaximizeCallback) __imp_glfwSetWindowMaximizeCallback = &glfwSetWindowMaximizeCallback;
decltype(&glfwSetWindowMonitor) __imp_glfwSetWindowMonitor = &glfwSetWindowMonitor;
decltype(&glfwSetWindowOpacity) __imp_glfwSetWindowOpacity = &glfwSetWindowOpacity;
decltype(&glfwSetWindowPos) __imp_glfwSetWindowPos = &glfwSetWindowPos;
decltype(&glfwSetWindowPosCallback) __imp_glfwSetWindowPosCallback = &glfwSetWindowPosCallback;
decltype(&glfwSetWindowShouldClose) __imp_glfwSetWindowShouldClose = &glfwSetWindowShouldClose;
decltype(&glfwSetWindowSize) __imp_glfwSetWindowSize = &glfwSetWindowSize;
decltype(&glfwSetWindowSizeCallback) __imp_glfwSetWindowSizeCallback = &glfwSetWindowSizeCallback;
decltype(&glfwSetWindowSizeLimits) __imp_glfwSetWindowSizeLimits = &glfwSetWindowSizeLimits;
decltype(&glfwSetWindowTitle) __imp_glfwSetWindowTitle = &glfwSetWindowTitle;
decltype(&glfwShowWindow) __imp_glfwShowWindow = &glfwShowWindow;
decltype(&glfwSwapBuffers) __imp_glfwSwapBuffers = &glfwSwapBuffers;
decltype(&glfwSwapInterval) __imp_glfwSwapInterval = &glfwSwapInterval;
decltype(&glfwTerminate) __imp_glfwTerminate = &glfwTerminate;
decltype(&glfwUpdateGamepadMappings) __imp_glfwUpdateGamepadMappings = &glfwUpdateGamepadMappings;
decltype(&glfwWaitEvents) __imp_glfwWaitEvents = &glfwWaitEvents;
decltype(&glfwWindowHint) __imp_glfwWindowHint = &glfwWindowHint;
decltype(&glfwWindowShouldClose) __imp_glfwWindowShouldClose = &glfwWindowShouldClose;
}
#endif

#pragma once
#include "workshop.h"
#ifdef __cplusplus
extern "C" {
#endif
// In-process C API for a cooperating editor host. Input data is copied.
// One UI thread per library. No loading, file writes or input polling.
typedef struct TwEditor TwEditor;
typedef struct {
 uint64_t vehicle, revision, frame;
 const BodyInput *bodies;
 int bodyCount;
 double vehicleToClip[16]; /* column-major, includes camera */
 double x,y,width,height;
 int textFocus,modal;
} TwFrame;
enum TwKind {TW_DOWN=1,TW_MOVE,TW_UP,TW_LOST_FOCUS,TW_TOGGLE,TW_ESCAPE,TW_ENTER,TW_UNDO,TW_CHAR};
typedef struct {
 uint64_t vehicle,revision,frame;
 int kind,alt,shift,character;
 double x,y; /* viewport pixels, including origin */
} TwInput;
typedef struct {
 int panel,editing,dragging,typing,selected,linked,dirty,tab,measurement;
 uint64_t vehicle,revision,frame;
} TwStatus;
typedef struct {
 uint64_t track;
 int slot,selected;
 double vehicleTransform[16];
} TwPart;
typedef struct {
 const uint32_t *pixels; /* opaque BGRA, borrowed until next panel call */
 int x,y,width,height,textureWidth,textureHeight;
} TwPanel;
enum {TW_SKIP=0,TW_USED=1,TW_APPLIED=2,TW_REJECTED=-1,TW_STALE=-2};
// Compare the expected revision, then publish all tracks as one operation.
// Return a strictly newer revision on success or zero with no changes.
// The host must not call the library from within these callbacks.
typedef uint64_t (*TwAccept)(void *,uint64_t vehicle,uint64_t expected,const CompiledTrack *,int count);
typedef void (*TwDraw)(void *,const TwPart *);
#ifdef TW_EDITOR_BUILD
#define TW_API __declspec(dllexport)
#else
#define TW_API __declspec(dllimport)
#endif
TW_API unsigned twEditorABI(void);
TW_API TwEditor *twEditorCreate(void);
TW_API void twEditorDestroy(TwEditor *);
TW_API void twEditorLeave(TwEditor *);
TW_API int twEditorLoad(TwEditor *,uint64_t vehicle,uint64_t revision,const TrackInput *,int count);
TW_API int twEditorFrame(TwEditor *,const TwFrame *);
TW_API int twEditorEvent(TwEditor *,const TwInput *,TwAccept accept,void *user);
TW_API int twEditorParts(TwEditor *,TwDraw draw,void *user);
TW_API int twEditorPanel(TwEditor *,TwPanel *);
TW_API int twEditorGuides(TwEditor *,ScreenGuides *);
TW_API int twEditorStatus(TwEditor *,TwStatus *);
#ifdef __cplusplus
}
#endif

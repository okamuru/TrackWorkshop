#pragma once
#include "swml_v4.h"
#include "editor.h"
#define TW_SERVICE_NAME "track_workshop.editor"
#define TW_SERVICE_VERSION 1u

// Published by Track Workshop. The owner of the live document calls these
// functions on the UI thread, inside the lifetime of the editor screen.
// No raw game objects or borrowed state survive a call.
typedef struct {
 swml_service_header header;
 uint64_t (*session)(void);
 int (*update)(uint64_t session, const TwFrame*, const TrackInput*, int count);
 int (*input)(uint64_t session, const TwInput*, TwAccept, void*);
 int (*parts)(uint64_t session, TwDraw, void*);
 int (*panel)(uint64_t session, TwPanel*);
 int (*guides)(uint64_t session, ScreenGuides*);
 int (*status)(uint64_t session, TwStatus*);
 void (*leave)(uint64_t session);
} TwEditorService;

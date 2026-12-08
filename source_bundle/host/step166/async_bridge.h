#ifndef SHADOWKEY_ASYNC_BRIDGE_H_
#define SHADOWKEY_ASYNC_BRIDGE_H_
#include <absl/base/nullability.h>
struct GuiAsync;
GuiAsync* absl_nullable GuiAsyncCreate();
int GuiAsyncOpen(GuiAsync* absl_nonnull async);
void GuiAsyncSchedule(GuiAsync* absl_nonnull async);
void GuiAsyncCancel(GuiAsync* absl_nonnull async);
int GuiAsyncDispatch(GuiAsync* absl_nullable async);
void GuiAsyncPark(GuiAsync* absl_nonnull async);
void GuiAsyncDestroy(GuiAsync* absl_nullable async);
#endif

#pragma once
struct Call501{
 uint64_t request{};int type{},playerOK=-1,outside=-1;
 bool animation{},completed{},camera{},accepted{},requested{},bypassed{};
 void log(const char* state,const char* stage="None",const char* why="None")const{
  if(!request||type<0||type>2)return;
  using namespace standalone;
  auto tri=[](int v){return v<0?"Unknown":v?"true":"false";};
  record("[WFS.CallDiagnostics] RequestID=%llu SelectedSupport=%d InputReceived=1 ScoreEnabled=%d CurrentScore=%d RequiredScore=%d ChargeAvailable=%d PlayerValid=%s IsExterior=%s CooldownRemaining=%d CurrentState=%s PDABypassed=%d AnimationStarted=%d AnimationCompleted=%d ExecutionRequested=%d ExecutionAccepted=%d CameraReady=%d FailureStage=%s FailureReason=%s",
    request,type,opt.score,bank.data.points,opt.score?opt.cost[type]:0,bank.data.charges[type],tri(playerOK),tri(outside),bank.wait(type,now()),state,bypassed,animation,completed,requested,accepted,camera,stage,why);
 }
} inline call501;
inline uint64_t attempts501{};
inline void committed501(){call501.log("Executing");}

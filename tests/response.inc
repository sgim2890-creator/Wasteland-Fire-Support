// A complete press and release may fit between two game timer callbacks.
{
 MSG event{};
 auto keyDown=[&](int k){event.message=WM_KEYDOWN;event.lParam=0;event.wParam=k;keys.latch(event);};
 keys.begin();
 for(int key:{cfg.exitKey,cfg.confirmKey,cfg.scanKey,cfg.RecoveryKey,VK_UP,VK_DOWN}){
  keyDown(key);
  CHECK(keys.press(key)&&!keys.press(key));
  event.lParam=LPARAM(1)<<30;keys.latch(event);
  CHECK(!keys.press(key));
 }
 keyDown(cfg.RequestKey);keyDown('B');CHECK(!keys.press(cfg.RequestKey)&&!keys.press('B'));
 keyDown(cfg.confirmKey);testKeys[cfg.confirmKey]=true;
 CHECK(keys.press(cfg.confirmKey)&&!keys.press(cfg.confirmKey));
 keyDown(cfg.confirmKey);CHECK(!keys.press(cfg.confirmKey));
 testKeys[cfg.confirmKey]=false;CHECK(!keys.press(cfg.confirmKey));
 event.message=WM_LBUTTONDOWN;keys.latch(event);CHECK(keys.press(1)&&!keys.press(1));
 event.message=WM_RBUTTONDBLCLK;keys.latch(event);CHECK(keys.press(2)&&!keys.press(2));
 keyDown(cfg.exitKey);keys.end();keys.begin();CHECK(!keys.press(cfg.exitKey));keys.end();
 Trigger local;
 CHECK(!local.sample(0,false,true)&&!local.sample(.1,false,true));
 CHECK(local.sample(.11,true,true)&&!local.sample(.12,true,true));
 local.sample(.13,false,true);local.sample(.22,false,true);
 CHECK(!local.sample(.23,true,true));
 local.sample(.24,false,true);local.sample(.33,false,true);
 CHECK(local.sample(.49,true,true)&&local.requests==2);
 puts("PASS sub-tick clicks, keyboard edges, repeat filtering, stale input, H debounce and re-arm");
}

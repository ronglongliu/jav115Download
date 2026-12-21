#include "MagnetFilter.h"
// JD137Flow. The two recognizers see the same touch in unspecified order.
- (id)copyButton:(JD137Menu *)m {
    if(!m.copier)return nil;
    id target=m.copier;
    if(m.parentCopy&&!([target accessibilityTraits]&UIAccessibilityTraitButton))target=m.parentCopy;
    if(([target accessibilityTraits]&UIAccessibilityTraitNotEnabled)||![target respondsToSelector:@selector(accessibilityActivate)])return nil;
    return target;
}
- (BOOL)sameMenu:(JD137Menu *)a current:(JD137Menu *)b {
    return a&&[b valid]&&a.opener==b.opener&&a.copier==b.copier&&a.pik==b.pik&&
        closeFrame(a.copyRect,b.copyRect)&&closeFrame(a.openRect,b.openRect)&&closeFrame(a.pikRect,b.pikRect);
}
- (int)candidate:(JD137Menu *)m here:(CGPoint)here same:(BOOL)same age:(double)age {
    if(![m valid])return JDNone;
    UIView *v=self.vc.viewIfLoaded;
    CGPoint p=UIAccessibilityConvertFrameToScreenCoordinates(CGRectMake(here.x,here.y,0.2,0.2),v).origin;
    CGRect r=m.copyRect;
    if(m.parentCopy)r=[m.parentCopy accessibilityFrame];
    CGRect q=m.parentOpen?[m.parentOpen accessibilityFrame]:m.openRect;
    r=CGRectInset(r,-MAX(0.,(44-r.size.width)*.5),-MAX(0.,(40-r.size.height)*.5));
    q=CGRectInset(q,-MAX(0.,(44-q.size.width)*.5),-MAX(0.,(40-q.size.height)*.5));
    BOOL front=[self ready],busy=self.phase!=JDIdle,cool=clockNow()<self.again,pik=CGRectContainsPoint(m.pikRect,p);
    BOOL copy=jd_tap(!m.truncated,(int)m.op,(int)m.cp,(int)m.pk,CGRectContainsPoint(r,p),
                      CGRectContainsPoint(m.openRect,p),pik,same,front,busy,cool,age);
    BOOL open=jd_tap(!m.truncated,(int)m.op,(int)m.cp,(int)m.pk,CGRectContainsPoint(q,p),
                      CGRectContainsPoint(m.copyRect,p),pik,same,front,busy,cool,age);
    return jd_pick(copy,open,open&&[self copyButton:m]!=nil);
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gr shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)other{
    return gr==self.tap&&other!=self.openGesture;
}
- (int)owner:(UIGestureRecognizer *)gr {
    return gr==self.tap?JDNative:(gr==self.openGesture?JDAuto:JDNone);
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gr shouldReceiveTouch:(UITouch *)t{
    @try{
        int owner=[self owner:gr];if(owner==JDNone)return NO;
        if(self.finger==t&&self.fingerTime==t.timestamp)return self.route==owner&&self.down!=nil;
        BOOL extra=self.finger&&self.finger!=t&&self.down&&
            self.finger.phase!=UITouchPhaseEnded&&self.finger.phase!=UITouchPhaseCancelled;
        self.finger=t;self.fingerTime=t.timestamp;self.down=nil;self.route=JDNone;
        if(self.phase!=JDIdle||extra){[self stop:@"second-touch"];return NO;}
        if(![self ready]||clockNow()<self.again||t.window!=self.vc.viewIfLoaded.window||
           t.type!=UITouchTypeDirect||t.tapCount>1||[t.view isKindOfClass:UIControl.class])return NO;
        JD137Menu *m=[self inspect];
        if(!m.seen){id<JDFlutterEngine> e=[(id<JDFlutterScreen>)self.vc engine];[e ensureSemanticsEnabled];return NO;}
        int route=[self candidate:m here:[t locationInView:gr.view] same:YES age:0];
        if(route==JDNone)return NO;
        UIPasteboard *board=UIPasteboard.generalPasteboard;if(!board)return NO;
        self.base=board.changeCount;self.pressed=clockNow();self.frameWindow=t.window;
        self.down=m;self.route=route;self.autoConsumed=NO;
        [self stage:route==JDNative?@"copy-down":@"open-down"];return route==owner;
    }@catch(NSException *e){[self stop:@"scan-error"];return NO;}
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gr{
    @try{
        int owner=[self owner:gr];
        if(owner==JDNone||owner!=self.route||!self.down||![self ready]||self.frameWindow!=gr.view.window)return NO;
        JD137Menu *a=self.down,*b=[self inspect];
        BOOL same=[self sameMenu:a current:b];
        BOOL ok=[self candidate:b here:[gr locationInView:gr.view] same:same age:clockNow()-self.pressed]==owner;
        self.down=ok?b:nil;[self stage:ok?@"match":@"moved"];return ok;
    }@catch(NSException *e){[self stop:@"match-error"];return NO;}
}
- (void)clearRequest{
    self.token++;self.down=nil;self.frameWindow=nil;self.phase=JDIdle;
    self.route=JDNone;self.autoConsumed=YES;
    self.generation=-1;self.webStart=0;self.base=-1;
    WKWebView *w=self.sheet;self.sheet=nil;
    if(w){w.navigationDelegate=nil;[w removeFromSuperview];[w stopLoading];}
}
- (void)stop:(NSString *)code{
    [self clearRequest];[self stage:code];
}
#include "Browser.inc"
- (void)waitNew:(NSUInteger)nonce{
    if(nonce!=self.token||self.phase!=JDWatch)return;
    @try{
        UIPasteboard *board=UIPasteboard.generalPasteboard;
        if(!board)return [self stop:@"board"];
        NSInteger now=board.changeCount;
        int state=jd_new(self.phase,[self ready],self.frameWindow==self.vc.viewIfLoaded.window,
            clockNow()-self.started,self.base,now);
        if(state==JDAbort)return [self stop:@"no-copy"];
        if(state==JDAwait){
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,35*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self waitNew:nonce];});return;
        }
        if(self.token!=nonce||self.phase!=JDWatch)return;
        self.observedChange=now;self.pendingChange=-1;self.pendingAt=0;
        NSString *raw=board.string;
        if(![raw isKindOfClass:NSString.class]||!raw.length)return [self stop:@"no-magnet"];
        NSData *utf8=[raw dataUsingEncoding:NSUTF8StringEncoding allowLossyConversion:NO];
        if(!utf8||!utf8.length||utf8.length>65536)return [self stop:@"no-magnet"];
        NSUInteger cap=utf8.length+utf8.length/8+2;
        NSMutableData *cleanBytes=[NSMutableData dataWithLength:cap];size_t cleanLen=0;
        if(!jd_filter_magnet(utf8.bytes,utf8.length,cleanBytes.mutableBytes,cap,&cleanLen)||!cleanLen)
            return [self stop:@"no-magnet"];
        NSString *clean=[[NSString alloc]initWithBytes:cleanBytes.bytes length:cleanLen encoding:NSUTF8StringEncoding];
        if(!clean.length||board.changeCount!=now)return [self stop:@"copy-changed"];
        NSInteger generation=now;
        if(![raw isEqualToString:clean]){
            board.string=clean;
            NSString *verify=board.string;
            generation=board.changeCount;
            if(![verify isEqualToString:clean]||generation<now)return [self stop:@"filter-failed"];
        }
        if(self.token!=nonce||self.phase!=JDWatch)return;
        self.observedChange=generation;self.pendingChange=-1;self.pendingAt=0;
        [self stage:@"magnet-ready"];
        [self beginBrowser:generation];
    }@catch(NSException *e){[self stop:@"copy-error"];}
}
- (void)startClipboardObserver{
    if(self.clipboardLoop||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    UIPasteboard *board=UIPasteboard.generalPasteboard;
    self.observedChange=board?board.changeCount:-1;self.pendingChange=-1;self.pendingAt=0;
    self.clipboardLoop=YES;
    dispatch_async(dispatch_get_main_queue(),^{[self pollClipboard];});
}
- (void)stopClipboardObserver{
    self.clipboardLoop=NO;self.observedChange=-1;self.pendingChange=-1;self.pendingAt=0;
}
- (void)pollClipboard{
    if(!self.clipboardLoop)return;
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive){[self stopClipboardObserver];return;}
    UIPasteboard *board=UIPasteboard.generalPasteboard;
    if(!board){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,150*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self pollClipboard];});return;}
    NSInteger now=board.changeCount;
    NSInteger oldPending=self.pendingChange;long long oldObserved=(long long)self.observedChange;
    long long observed=oldObserved,pending=(long long)self.pendingChange;
    int decision=jd_clip_event(self.clipboardLoop,YES,self.phase==JDIdle,[self ready],
        clockNow()<self.again,(long long)now,&observed,&pending,
        self.pendingAt>0?clockNow()-self.pendingAt:0);
    self.observedChange=(NSInteger)observed;self.pendingChange=(NSInteger)pending;
    if(decision==JDClipWait){if(self.pendingChange!=oldPending)self.pendingAt=clockNow();}
    else if(decision==JDClipExpired){self.pendingAt=0;[self stage:@"copy-timeout"] ;}
    else if(decision==JDClipTrigger){
        double copyAt=self.pendingAt;self.pendingAt=0;
        self.base=(NSInteger)oldObserved;self.started=copyAt>0?copyAt:clockNow();
        self.frameWindow=self.vc.viewIfLoaded.window;self.down=nil;self.route=JDNone;self.autoConsumed=YES;self.phase=JDWatch;
        NSUInteger seq=++self.token;[self stage:@"clipboard-copy"];
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,35*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self waitNew:seq];});
    }
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,150*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self pollClipboard];});
}
- (void)copyTap:(UITapGestureRecognizer *)gr{
    @try{
        if(gr!=self.tap||!self.down||!jd_owned(self.route,JDNative,gr.state==UIGestureRecognizerStateEnded,
                gr.view.window==self.frameWindow,[self ready],self.phase,clockNow()<self.again))return;
        // No activation on this path. Use the pre-touch generation captured at touch-down.
        self.down=nil;
#if JD_DIAG
        self.nHit++;
#endif
        self.phase=JDWatch;self.started=clockNow();NSUInteger seq=++self.token;
        [self stage:@"wait-native"];
        dispatch_async(dispatch_get_main_queue(),^{[self waitNew:seq];});
    }@catch(NSException *e){[self stop:@"tap-error"];}
}
- (void)openTap:(UITapGestureRecognizer *)gr{
    @try{
        if(gr!=self.openGesture||!self.down||!jd_owned(self.route,JDAuto,gr.state==UIGestureRecognizerStateEnded,
                gr.view.window==self.frameWindow,[self ready],self.phase,clockNow()<self.again))return;
        JD137Menu *prior=self.down;self.down=nil;
        self.phase=JDWatch;NSUInteger seq=++self.token;
#if JD_DIAG
        self.nAuto++;
#endif
        JD137Menu *fresh=[self inspect];
        BOOL same=[self sameMenu:prior current:fresh];
        id target=same?[self copyButton:fresh]:nil;
        UIPasteboard *board=UIPasteboard.generalPasteboard;
        NSInteger before=board?board.changeCount:-1;
        if(!jd_auto(self.route,self.phase,same,seq==self.token&&before>=0&&before==self.base,
                    target!=nil,[self ready]&&self.frameWindow==gr.view.window,self.autoConsumed)){
            if(seq==self.token)[self stop:@"open-changed"];return;
        }
        self.base=before;self.autoConsumed=YES;self.started=clockNow();
        [self stage:@"auto-copy"];
        BOOL accepted=[target accessibilityActivate];
        if(seq!=self.token||self.phase!=JDWatch)return;
        // Never activate another element as a fallback or consume an earlier clipboard item.
        if(!accepted){[self stop:@"no-action"];return;}
        [self stage:@"wait-auto"];
        dispatch_async(dispatch_get_main_queue(),^{[self waitNew:seq];});
    }@catch(NSException *e){[self stop:@"open-error"];}
}

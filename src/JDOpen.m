// JDCopy115 1.3.7. Observe manual Copy; only Open activates the current menu's Copy action.
#import <UIKit/UIKit.h>
#import <WebKit/WebKit.h>
#import <objc/runtime.h>
#import <math.h>
#include "CopyGate.h"
#ifndef JD_DIAG
#define JD_DIAG 0
#endif
@protocol JDFlutterEngine <NSObject>
- (void)ensureSemanticsEnabled;
@end
@protocol JDFlutterScreen <NSObject>
- (id<JDFlutterEngine>)engine;
@end
static BOOL hostOK(void){
    NSBundle *b=NSBundle.mainBundle; NSDictionary *m=b.infoDictionary;
    return [b.bundlePath.pathExtension isEqual:@"app"]&&!m[@"NSExtension"]&&
      [m[@"CFBundleExecutable"] isEqual:@"Runner"]&&[m[@"CFBundleName"] isEqual:@"Astarte"]&&
      ([b.bundleIdentifier isEqual:@"com.javdb6.com"]||[m[@"CFBundleDisplayName"] isEqual:@"JavDB"]);
}
static double clockNow(void){return NSProcessInfo.processInfo.systemUptime;}
static BOOL live(UIWindow *w){
    return NSThread.isMainThread&&w&&w.isKeyWindow&&!w.hidden&&w.windowLevel==UIWindowLevelNormal&&
      UIApplication.sharedApplication.applicationState==UIApplicationStateActive&&w.windowScene.activationState==UISceneActivationStateForegroundActive;
}
static BOOL sane(CGRect r){
    return !CGRectIsEmpty(r)&&!CGRectIsInfinite(r)&&isfinite(r.origin.x)&&isfinite(r.origin.y)&&isfinite(r.size.width)&&isfinite(r.size.height);
}
static BOOL closeFrame(CGRect a,CGRect b){
    return fabs(CGRectGetMidX(a)-CGRectGetMidX(b))<6 && fabs(CGRectGetMidY(a)-CGRectGetMidY(b))<6 &&
      fabs(CGRectGetWidth(a)-CGRectGetWidth(b))<12 && fabs(CGRectGetHeight(a)-CGRectGetHeight(b))<12;
}
// 1 = Open, 2 = Copy, 3 = PikPak. Never inspect accessibilityValue or text fields.
static int role(NSString *s){
    if(![s isKindOfClass:NSString.class]||!s.length||s.length>64)return 0;
    static NSCharacterSet *ignore;static NSSet *opens,*copies;
    static dispatch_once_t once;dispatch_once(&once,^{
        NSMutableCharacterSet *c=NSCharacterSet.whitespaceAndNewlineCharacterSet.mutableCopy;
        [c addCharactersInRange:NSMakeRange(0xe000,0x1900)];
        [c addCharactersInString:@"\u200b\u200e\u200f\ufe0f\ufffc\ufeff"];ignore=c.copy;
        opens=[NSSet setWithArray:@[@"打開",@"打开",@"開啟",@"open",@"打开磁链",@"打開磁鏈"]];
        copies=[NSSet setWithArray:@[@"复制",@"複製",@"拷贝",@"拷貝",@"copy",@"复制链接",@"複製鏈接",@"複製連結",@"copylink",@"复制磁链",@"複製磁鏈"]];
    });
    NSString *a=[[s.lowercaseString componentsSeparatedByCharactersInSet:ignore] componentsJoinedByString:@""];
    if([a containsString:@"pikpak"]&&a.length<=27)return 3;
    return [opens containsObject:a]?1:[copies containsObject:a]?2:0;
}
@interface JD137Menu:NSObject
@property(nonatomic,strong) id opener,copier,pik,parentCopy,parentOpen;
@property(nonatomic) CGRect openRect,copyRect,pikRect,screen;
@property(nonatomic) NSUInteger op,cp,pk,seen;
@property(nonatomic) BOOL truncated;
@property(nonatomic,strong) NSHashTable *visited;
- (void)scan:(id)node parent:(id)button level:(int)level;
- (BOOL)valid;
@end
@implementation JD137Menu
- (void)scan:(id)node parent:(id)button level:(int)level{
    if(!node||self.truncated||[self.visited containsObject:node])return;
    if(level>30||self.seen>=JD_NODE_LIMIT){self.truncated=YES;return;}
    self.seen++;[self.visited addObject:node];
    if([node isKindOfClass:UITextField.class]||[node isKindOfClass:UITextView.class])return;
    if([node isKindOfClass:UIView.class]&&[(UIView*)node isHidden])return;
    if([node isAccessibilityElement]){
        CGRect f=[node accessibilityFrame];
        if(sane(f)&&CGRectContainsPoint(self.screen,CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)))&&
           !([node accessibilityTraits]&UIAccessibilityTraitNotEnabled)){
            int k=role([node accessibilityLabel]);
            if(k==1){self.op++;self.opener=node;self.openRect=f;
                if(button&&([button accessibilityTraits]&UIAccessibilityTraitButton)&&!([button accessibilityTraits]&UIAccessibilityTraitNotEnabled)){
                    CGRect q=[button accessibilityFrame];
                    if(sane(q)&&CGRectContainsRect(CGRectInset(q,-1,-1),f)&&q.size.height<=104)self.parentOpen=button;
                }
            }
            if(k==2){self.cp++; self.copier=node;self.copyRect=f;
                if(button&&[button accessibilityTraits]&UIAccessibilityTraitButton){
                    CGRect q=[button accessibilityFrame];
                    if(sane(q)&&CGRectContainsRect(CGRectInset(q,-1,-1),f)&&q.size.height<=104)self.parentCopy=button;
                }
            }
            if(k==3){self.pk++;self.pik=node;self.pikRect=f;}
        }
    }
    NSInteger n=[node accessibilityElementCount];
    if(n==NSNotFound||n<=0)return;
    if(n>JD_NODE_LIMIT){self.truncated=YES;return;}
    id ancestor=nil;
    for(NSInteger i=0;i<n&&!self.truncated;i++){
        id child=[node accessibilityElementAtIndex:i];if(!child||child==node)continue;
        [self scan:child parent:ancestor level:level+1];
        if(!i&&[NSStringFromClass([node class]) hasSuffix:@"SemanticsObjectContainer"]&&
           [child isAccessibilityElement]&&![child accessibilityLabel].length&&([child accessibilityTraits]&UIAccessibilityTraitButton))ancestor=child;
    }
}
- (BOOL)valid{
    if(self.truncated||self.op!=1||self.cp!=1||self.pk!=1)return NO;
    CGRect a=self.openRect,b=self.copyRect,c=self.pikRect;
    if(CGRectIntersectsRect(a,b)||CGRectIntersectsRect(a,c)||CGRectIntersectsRect(b,c))return NO;
    if(a.size.height>126||b.size.height>126||c.size.height>126)return NO;
    if(self.parentCopy){CGRect q=[self.parentCopy accessibilityFrame];if(CGRectIntersectsRect(q,a)||CGRectIntersectsRect(q,c))self.parentCopy=nil;}
    if(self.parentOpen){CGRect q=[self.parentOpen accessibilityFrame];if(CGRectIntersectsRect(q,b)||CGRectIntersectsRect(q,c))self.parentOpen=nil;}
    return CGRectGetHeight(CGRectUnion(a,CGRectUnion(b,c)))<=450 && self.opener&&self.copier&&self.pik;
}
@end

@interface JD137Flow:NSObject <UIGestureRecognizerDelegate,WKNavigationDelegate>
@property(nonatomic,strong) WKWebView *sheet;
@property(nonatomic) NSInteger generation;
@property(nonatomic) int phase;
@property(nonatomic) double webStart;
- (void)clearRequest;
- (void)stop:(NSString *)code;
- (void)beginBrowser:(NSInteger)revision;
- (void)startClipboardObserver;
- (void)stopClipboardObserver;
- (void)pollClipboard;
@property(nonatomic,weak) UIViewController *vc;
@property(nonatomic,weak) UIWindow *frameWindow;
@property(nonatomic,strong) UITapGestureRecognizer *tap,*openGesture;
@property(nonatomic,strong) JD137Menu *down;
@property(nonatomic,weak) UITouch *finger;
@property(nonatomic) double fingerTime;
@property(nonatomic) int route;
@property(nonatomic) BOOL autoConsumed;
@property(nonatomic) NSUInteger token;
@property(nonatomic) double started,pressed,again;
@property(nonatomic) NSInteger base,observedChange,pendingChange;
@property(nonatomic) double pendingAt;
@property(nonatomic) BOOL clipboardLoop;
#if JD_DIAG
@property(nonatomic,strong) UILabel *diag;
@property(nonatomic) NSInteger nodes,nOpen,nCopy,nPik,nHit,nAuto;
@property(nonatomic) BOOL semantics;
#endif
@end
@implementation JD137Flow
- (BOOL)ready{
    UIViewController *c=self.vc;UIView *v=c.viewIfLoaded;
    return c&&v&&live(v.window)&&!v.hidden&&v.alpha>0.5&&!c.presentedViewController&&!c.isBeingDismissed;
}
- (void)stage:(NSString *)name{
#if JD_DIAG
    UIWindow *w=self.vc.viewIfLoaded.window;if(!live(w))return;
    if(!self.diag){UILabel *l=[UILabel new];l.textColor=UIColor.systemYellowColor;l.backgroundColor=[UIColor.blackColor colorWithAlphaComponent:.86];l.userInteractionEnabled=NO;l.accessibilityElementsHidden=YES;l.numberOfLines=2;l.font=[UIFont monospacedSystemFontOfSize:11 weight:UIFontWeightSemibold];l.textAlignment=NSTextAlignmentCenter;l.adjustsFontSizeToFitWidth=YES;l.minimumScaleFactor=.72;l.autoresizingMask=UIViewAutoresizingFlexibleWidth;self.diag=l;}
    UILabel *l=self.diag;l.frame=CGRectMake(6,w.safeAreaInsets.top+1,w.bounds.size.width-12,35);
    l.text=[NSString stringWithFormat:@"JD139 DIAG  AX:%d N:%ld  O:%ld C:%ld P:%ld\nCopy:%ld Open:%ld  %@",self.semantics,(long)self.nodes,(long)self.nOpen,(long)self.nCopy,(long)self.nPik,(long)self.nHit,(long)self.nAuto,name];
    if(l.superview!=w){[l removeFromSuperview];[w addSubview:l];}l.hidden=NO;[w bringSubviewToFront:l];
#endif
}
- (JD137Menu *)inspect{
    if(![self ready])return nil;
    UIView *v=self.vc.viewIfLoaded;
    JD137Menu *m=[JD137Menu new];m.visited=[NSHashTable hashTableWithOptions:NSPointerFunctionsObjectPointerPersonality];
    m.screen=UIAccessibilityConvertFrameToScreenCoordinates(v.bounds,v);
    NSArray *roots=v.accessibilityElements;
    if([roots isKindOfClass:NSArray.class]&&roots.count<=32){
        for(id r in roots)[m scan:r parent:nil level:0];
    }
    m.visited=nil;
#if JD_DIAG
    self.nodes=m.seen;self.nOpen=m.op;self.nCopy=m.cp;self.nPik=m.pk;
    [self stage:m.truncated?@"limit":[m valid]?@"menu":@"scan"];
#endif
    return m;
}
#include "Copy.inc"
- (UIViewController *)flutter:(UIViewController *)c depth:(NSInteger)d{
    if(!c||d>7||!c.isViewLoaded||!live(c.viewIfLoaded.window)||c.viewIfLoaded.hidden)return nil;
    if(c.presentedViewController)return [self flutter:c.presentedViewController depth:d+1];
    Class fl=NSClassFromString(@"FlutterViewController");
    if(fl&&[c isKindOfClass:fl]&&[c respondsToSelector:@selector(engine)])return c;
    if([c isKindOfClass:UINavigationController.class])return [self flutter:[(UINavigationController*)c visibleViewController] depth:d+1];
    if([c isKindOfClass:UITabBarController.class])return [self flutter:[(UITabBarController*)c selectedViewController] depth:d+1];
    for(UIViewController *kid in c.childViewControllers.reverseObjectEnumerator){
        UIViewController *f=[self flutter:kid depth:d+1];if(f)return f;
    }
    return nil;
}
- (void)attach{
    @try{
        if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
        UIViewController *f=nil;
        for(UIScene *scene in UIApplication.sharedApplication.connectedScenes){
            if(![scene isKindOfClass:UIWindowScene.class]||scene.activationState!=UISceneActivationStateForegroundActive)continue;
            for(UIWindow *w in ((UIWindowScene *)scene).windows)if(live(w)){
                UIViewController *q=[self flutter:w.rootViewController depth:0];if(q&&f&&q!=f)return;if(q)f=q;
            }
        }
        if(!f)return;
        id<JDFlutterEngine> e=[(id<JDFlutterScreen>)f engine];
        if(![e respondsToSelector:@selector(ensureSemanticsEnabled)])return;
        if(self.vc!=f||self.tap.view!=f.viewIfLoaded||self.openGesture.view!=f.viewIfLoaded){
            [self clearRequest];[self.tap.view removeGestureRecognizer:self.tap];
            [self.openGesture.view removeGestureRecognizer:self.openGesture];self.vc=f;
            // Manual Copy must receive its original touch sequence unchanged.
            UITapGestureRecognizer *t=[[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(copyTap:)];
            t.delegate=self;t.numberOfTouchesRequired=1;t.numberOfTapsRequired=1;
            t.delaysTouchesBegan=NO;t.delaysTouchesEnded=NO;t.cancelsTouchesInView=NO;
            t.allowedTouchTypes=@[@(UITouchTypeDirect)];[f.view addGestureRecognizer:t];self.tap=t;
            // Only a matched Open uses a consuming recognizer instead of the host opener.
            UITapGestureRecognizer *o=[[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(openTap:)];
            o.delegate=self;o.numberOfTouchesRequired=1;o.numberOfTapsRequired=1;
            o.delaysTouchesBegan=YES;o.delaysTouchesEnded=YES;o.cancelsTouchesInView=YES;
            o.allowedTouchTypes=@[@(UITouchTypeDirect)];[f.view addGestureRecognizer:o];self.openGesture=o;
        }
        if(!f.view.accessibilityElements.count)[e ensureSemanticsEnabled];
#if JD_DIAG
        self.semantics=YES;
        if(!self.diag.superview||self.diag.superview!=f.viewIfLoaded.window)[self stage:@"ready"];
        else self.diag.hidden=NO;
#endif
    }@catch(NSException *ex){[self clearRequest];[self stage:@"attach-error"];}
}
- (void)schedule{
    for(NSNumber *n in @[@0,@360,@1280])dispatch_after(dispatch_time(DISPATCH_TIME_NOW,n.intValue*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self attach];});
}
- (void)install{
    NSNotificationCenter *c=NSNotificationCenter.defaultCenter;NSOperationQueue *main=NSOperationQueue.mainQueue;
    for(NSString *s in @[UIApplicationDidBecomeActiveNotification,UIWindowDidBecomeKeyNotification,UISceneDidActivateNotification])
        [c addObserverForName:s object:nil queue:main usingBlock:^(NSNotification *n){[self startClipboardObserver];[self schedule];}];
    for(NSString *s in @[UIApplicationWillResignActiveNotification,UIWindowDidResignKeyNotification,UISceneWillDeactivateNotification])
        [c addObserverForName:s object:nil queue:main usingBlock:^(NSNotification *n){
            if([s isEqual:UIWindowDidResignKeyNotification]&&n.object!=self.vc.viewIfLoaded.window)return;
            [self clearRequest];
            if([s isEqual:UIApplicationWillResignActiveNotification])[self stopClipboardObserver];
#if JD_DIAG
            self.diag.hidden=YES;
#endif
        }];
#if JD_DIAG
    [c addObserverForName:@"FlutterSemanticsUpdate" object:nil queue:main usingBlock:^(NSNotification *n){
        if(self.phase==JDIdle&&self.vc==n.object&&[self ready]&&!self.diag.superview)[self stage:@"tree"];
    }];
#endif
    [self startClipboardObserver];
    [self schedule];
}
@end
__attribute__((constructor)) static void startJD137(void){
    dispatch_async(dispatch_get_main_queue(),^{@autoreleasepool{
        if(!hostOK()||NSClassFromString(@"MRL121Action")||NSClassFromString(@"JD130Flow")||NSClassFromString(@"JD132Flow")||NSClassFromString(@"JD133Flow")||NSClassFromString(@"JD134Flow")||NSClassFromString(@"JD135Flow")||NSClassFromString(@"JD136Flow"))return;
        const void *key=(const void *)sel_registerName("jd_open115_semantic_action_130");
        if(objc_getAssociatedObject(NSBundle.mainBundle,key))return;
        JD137Flow *session=[JD137Flow new];objc_setAssociatedObject(NSBundle.mainBundle,key,session,OBJC_ASSOCIATION_RETAIN_NONATOMIC);[session install];
    }});
}

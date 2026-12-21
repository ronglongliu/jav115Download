#pragma once
// A new copy only signals intent. The payload is never an input to this module.
#define JD_NODE_LIMIT 420
#define JD_TAP_MAX 0.9
#define JD_WAIT 1.5
#define JD_WEB_WAIT 3.5
#define JD_COOLDOWN 1.2
#define JD_ENTRY "oof.disk://openurl/http://115.com/lx?taskdg=1&url="

enum { JDIdle=0, JDWatch, JDWeb, JDClaimed };
enum { JDAbort=-1, JDAwait=0, JDNew=1 };
static inline int jd_tap(int clean, int opens, int copies, int piks, int copyHit,
                         int openHit, int pikHit, int same, int front, int busy,
                         int cooldown, double age){
    return clean && opens==1 && copies==1 && piks==1 && copyHit && !openHit && !pikHit &&
           same && front && !busy && !cooldown && age>=0. && age<=JD_TAP_MAX;
}
// Physical Copy is an observer. Only a confirmed Open may claim exactly one AX activation.
enum { JDNone=0, JDNative=1, JDAuto=2 };
static inline int jd_pick(int copy, int open, int actionable){
    if(!!copy==!!open)return JDNone;
    return copy ? JDNative : (actionable ? JDAuto : JDNone);
}
static inline int jd_owned(int selected,int handler,int end,int sameWindow,int front,int phase,int cool){
    return (selected==JDNative||selected==JDAuto) && selected==handler && end && sameWindow && front && phase==JDIdle && !cool;
}
static inline int jd_auto(int source,int phase,int sameMenu,int fresh,int enabled,int front,int consumed){
    return source==JDAuto && phase==JDWatch && sameMenu && fresh && enabled && front && !consumed;
}
static inline int jd_new(int phase, int front, int same, double age, long long base, long long now){
    if(phase!=JDWatch || !front || !same || !(age>=0. && age<=JD_WAIT) || base<0 || now<base)return JDAbort;
    return now>base ? JDNew : JDAwait;
}
static inline int jd_live(int phase, int same, int front, int window, double age, long long stamp, long long now){
    return (phase==JDWeb || phase==JDClaimed) && same && front && window && age>=0. &&
           age<=JD_WEB_WAIT && stamp>=0 && stamp==now;
}
// Grant the one transition Web -> Claimed only for this view's exact top-level GET.
static inline int jd_claim(int phase,int live,int mainFrame,int exact,int get){
    return phase==JDWeb && live && mainFrame && exact && get;
}
static inline int jd_dispatch(int phase,int live,int token){
    return phase==JDClaimed && live && token;
}
enum { JDClipExpired=-1, JDClipNone=0, JDClipBaseline=1, JDClipWait=2, JDClipTrigger=3 };
static inline int jd_clip_event(int loop,int front,int idle,int ready,int cool,long long now,
                                long long *observed,long long *pending,double age){
    if(!loop||!front||!observed||!pending)return JDClipNone;
    if(*observed<0){*observed=now;*pending=-1;return JDClipBaseline;}
    if(now<*observed){*observed=now;*pending=-1;return JDClipBaseline;}
    if(now==*observed)return JDClipNone;
    if(!idle)return JDClipNone;
    if(*pending!=now){*pending=now;return JDClipWait;}
    if(age>JD_WAIT){*observed=now;*pending=-1;return JDClipExpired;}
    if(ready&&!cool){*observed=now;*pending=-1;return JDClipTrigger;}
    return JDClipWait;
}

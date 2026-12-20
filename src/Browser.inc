// JD136Flow: a single off-screen WebKit request, never a page, script or URL template.
- (BOOL)current:(WKWebView *)w {
    if(!w||w!=self.sheet||![self ready])return NO;
    UIPasteboard *board=UIPasteboard.generalPasteboard;
    return board && jd_live(self.phase,self.sheet==w,[self ready],self.frameWindow&&
        w.window==self.frameWindow&&self.vc.viewIfLoaded.window==self.frameWindow,
        clockNow()-self.webStart,self.generation,board.changeCount);
}
- (void)beginBrowser:(NSInteger)revision {
    if(self.phase!=JDWatch||self.sheet||![self ready]||!self.frameWindow)return [self stop:@"inactive"];
    NSURL *entry=[NSURL URLWithString:@JD_ENTRY];
    if(![entry.absoluteString isEqualToString:@JD_ENTRY])return [self stop:@"bad-entry"];
    NSUInteger seq=self.token;
    self.generation=revision;self.webStart=clockNow();self.phase=JDWeb;
    WKWebViewConfiguration *cfg=[WKWebViewConfiguration new];
    cfg.websiteDataStore=WKWebsiteDataStore.nonPersistentDataStore;
    cfg.defaultWebpagePreferences.allowsContentJavaScript=NO;
    cfg.dataDetectorTypes=WKDataDetectorTypeNone;
    WKWebView *w=[[WKWebView alloc] initWithFrame:CGRectMake(-4,-4,1,1) configuration:cfg];
    if(self.token!=seq||self.phase!=JDWeb)return;
    if(!w)return [self stop:@"init-fail"];
    self.sheet=w;w.navigationDelegate=self;w.userInteractionEnabled=NO;
    w.accessibilityElementsHidden=YES;w.allowsLinkPreview=NO;w.opaque=NO;
    [self.frameWindow insertSubview:w atIndex:0];
    if(![self current:w])return [self stop:@"stale"];
    [self stage:@"web-request"];
    NSURLRequest *request=[NSURLRequest requestWithURL:entry];
    if(![w loadRequest:request]&&self.token==seq&&self.phase==JDWeb)return [self stop:@"request-fail"];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(JD_WEB_WAIT*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
        if(self.token==seq&&self.sheet==w)[self stop:@"timeout"];
    });
}
// Like an in-app browser: cancel the custom-scheme navigation in WebKit and
// dispatch the same exact URL to iOS. Never send the nested http URL on its own.
- (void)webView:(WKWebView *)w decidePolicyForNavigationAction:(WKNavigationAction *)a decisionHandler:(void (^)(WKNavigationActionPolicy))decision {
    if(!decision)return;
    if(w!=self.sheet||self.phase!=JDWeb){decision(WKNavigationActionPolicyCancel);return;}
    BOOL called=NO;
    @try{
        NSURL *entry=a.request.URL;
        BOOL ok=jd_claim(self.phase,[self current:w],a.targetFrame.isMainFrame,
            [entry.absoluteString isEqualToString:@JD_ENTRY],[a.request.HTTPMethod isEqualToString:@"GET"]);
        if(ok)self.phase=JDClaimed;
        NSUInteger seq=self.token;
        called=YES;decision(WKNavigationActionPolicyCancel);
        if(self.token!=seq||w!=self.sheet)return;
        if(!ok)return [self stop:@"nav-deny"];
        [self stage:@"115-nav"];
        dispatch_async(dispatch_get_main_queue(),^{
            if(self.token!=seq||w!=self.sheet)return;
            @try{
                if(!jd_dispatch(self.phase,[self current:w],self.token==seq)||
                   ![entry.absoluteString isEqualToString:@JD_ENTRY])return [self stop:@"stale-nav"];
                // Retire this view, callback token and request BEFORE the one system call.
                [self clearRequest];self.again=clockNow()+JD_COOLDOWN;
                NSUInteger launch=self.token;
                [self stage:@"115"];
                [UIApplication.sharedApplication openURL:entry options:@{} completionHandler:^(BOOL ok){
                    dispatch_async(dispatch_get_main_queue(),^{if(self.token==launch)[self stage:ok?@"accepted":@"refused"];});
                }];
            }@catch(NSException *e){[self stop:@"send-error"];}
        });
    }@catch(NSException *e){if(!called)decision(WKNavigationActionPolicyCancel);if(w==self.sheet)[self stop:@"nav-error"];}
}
- (void)webView:(WKWebView *)w didFailProvisionalNavigation:(WKNavigation *)nav withError:(NSError *)error {
    if(w==self.sheet&&self.phase==JDWeb)[self stop:@"nav-fail"];
}
- (void)webView:(WKWebView *)w didFailNavigation:(WKNavigation *)nav withError:(NSError *)error {
    if(w==self.sheet&&self.phase==JDWeb)[self stop:@"load-fail"];
}
- (void)webViewWebContentProcessDidTerminate:(WKWebView *)w {
    if(w==self.sheet)[self stop:@"web-exit"];
}

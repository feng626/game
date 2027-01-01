// In-world cues are also used by the simulation, which only knows the
// default action names. Replace whole key tokens in one pass. Swapping J
// and K must never translate the replacement a second time.
struct Hints {
    static inline thread_local const desk::Preferences *active=nullptr;
    const desk::Preferences *previous;
    static bool custom(const desk::Preferences *cfg){
        return cfg&&!std::equal(std::begin(cfg->keys),std::end(cfg->keys),desk::scan);
    }
    explicit Hints(const desk::Preferences *map):previous(active){active=custom(map)?map:nullptr;}
    ~Hints(){active=previous;}
    static NSString *shortName(int k){
        if(k==42)return @"＼";
        if(k==51)return @"⌫";
        if(k==36)return @"↵";
        if(k==49)return @"␣";
        if(k>=82&&k<=92&&k!=90){
            const auto label=desk::label(k);
            return [NSString stringWithFormat:@"#%c",label[strlen(label)-1]];
        }
        return [NSString stringWithUTF8String:desk::label(k)];
    }
    static NSString *show(NSString *s,const desk::Preferences* map=active){
        if(!map||!s.length)return s;
        const NSUInteger n=s.length;
        auto letter=[](unichar c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z');};
        constexpr char names[]="WASDJK BQEF XCIU";
        static_assert(sizeof(names)==desk::entries+1);
        NSMutableString *result=nil;
        NSUInteger mark=0;
        for(NSUInteger i=0;i<n;i++){
            unichar c=[s characterAtIndex:i];
            int id=-1;
            NSUInteger take=1;
            if(c>='A'&&c<='Z'){
                if((i&&letter([s characterAtIndex:i-1]))||(i+1<n&&letter([s characterAtIndex:i+1])))continue;
                for(int j=0;j<desk::entries;j++)if(c==names[j]){id=j;break;}
            }else if((c==0x7a7a||c==0x56de)&&i+1<n){
                unichar second=[s characterAtIndex:i+1];
                if(c==0x7a7a&&second==0x683c)id=6;
                if(c==0x56de&&second==0x8f66)id=11;
                take=2;
            }
            if(id<0||desk::scan[id]==map->keys[id])continue;
            if(!result)result=[NSMutableString stringWithCapacity:n];
            [result appendString:[s substringWithRange:NSMakeRange(mark,i-mark)]];
            [result appendString:shortName(map->keys[id])];
            i+=take-1;mark=i+1;
        }
        if(!result)return s;
        [result appendString:[s substringFromIndex:mark]];
        return result;
    }
};

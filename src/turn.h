/* A call on the HMI thread after some time, the way CFW does it itself: PluginApp::post of BMW with a static
 * Runnable, {vptr} with the table {offset, typeinfo, D1, D0, run}. CFW offers modules no timer of their own. */
#include <string.h>
void *dlopen(const char *,int); /* declared as in CFW: no extra header of QNX needed */
void *dlsym(void *,const char *);
typedef void (*HmiPost)(void *app,void *runnable,unsigned ms);
static HmiPost hmi_post;
static void (*turn_function)(void);
static int turn_pending;
static void turn_nothing(void *self) { (void)self; }
static void turn_run(void *self)
{
    (void)self;
    turn_pending=0;
    turn_function();
}
/* From a callback of the module only. Returns -1 if this CIC cannot do it. */
static int turn_after(void *app,void (*function)(void),unsigned ms)
{
    static void *table[5],*runnable[1];
    void (*nothing)(void *)=turn_nothing,(*run)(void *)=turn_run;
    if(turn_pending) return 0;
    if(!hmi_post) {
        void *self=dlopen(NULL,2 /* RTLD_NOW */),*found=self?dlsym(self,"_ZN3bmw9PluginApp4postEPNS_8RunnableEj"):NULL;
        memcpy(&hmi_post,&found,sizeof found); /* C has no cast from a pointer to a function */
    }
    if(!hmi_post || !app) return -1;
    memcpy(&table[2],&nothing,sizeof nothing);
    memcpy(&table[3],&nothing,sizeof nothing);
    memcpy(&table[4],&run,sizeof run);
    runnable[0]=&table[2];
    turn_function=function;
    turn_pending=1;
    hmi_post(app,runnable,ms);
    return 0;
}

/* The name of a page and how a row of it is drawn full screen. With the lock held. */
static const char *page_title(int page)
{
    return page==XD_VTG?T("Transfer case","Caja de transferencia","Verteilergetriebe","Boîte de transfert","Ripartitore",
                "Verdeelbak","Caixa de transferência","Skrzynia rozdzielcza","Раздаточная коробка"):
        page==XD_MAIN?"xDrive":confirm_bench?T("Transfer case","Caja de transferencia","Verteilergetriebe","Boîte de transfert","Ripartitore",
                "Verdeelbak","Caixa de transferência","Skrzynia rozdzielcza","Раздаточная коробка"):T("DSC faults","Averías del DSC","DSC-Fehler","Défauts DSC","Guasti DSC",
                "DSC-fouten","Erros DSC","Błędy DSC","Ошибки DSC");
}
static int row_style(int page,int row)
{
    if(page==XD_CONFIRM) return row==4?XD_DANGER:row?XD_NOTE:XD_NORMAL;
    if(page==XD_FAULT && row==2)
        return !busy && current.fault_count>0 && stopped(time(NULL))?XD_DANGER:XD_NOTE;
    if((page==XD_FAULT || page==XD_VTG) && row==1 && busy) return XD_NOTE;
    if(page==XD_MAIN && !row) return XD_STATE;
    if(page==XD_MAIN && row==TOGGLE && toggle_action()==DO_NOTHING) return XD_NOTE;
    if(page==XD_MAIN && row==AUTO && !automatic && !auto_allowed(&current)) return XD_NOTE;
    return page==XD_MAIN && row>LANGUAGE?XD_NOTE:XD_NORMAL;
}
/* What drives as far as the car says: 1 all wheels, 0 the rear ones, -1 not known. Before the first change a
 * car with a VGSG only gives the state of its clutch: ready and without a fault is all-wheel drive. */
static int car_drive(void)
{
    if(current.lmv>=0) return current.lmv;
    return !forced && current.clutch==2?1:-1;
}
/* One text of the car on the main page, with the drawing and the switches. With the lock held. */
static void car_message(int i,XdMsg *m)
{
    int drive=car_drive(),action=toggle_action();
    const Vtg *v=&current.vtg;
    memset(m,0,sizeof *m);
    m->kind=XD_CAR; m->index=i; m->page=XD_MAIN;
    m->count=drive<0?XD_CAR_NONE:(check_on && drive!=1) || (check_off && drive!=0)?XD_CAR_WAIT:drive?XD_CAR_AWD:XD_CAR_RWD;
    if(action!=DO_NOTHING && (drive>=0 || check_on || check_off || forced)) m->focus|=XD_DRIVE_SWITCH;
    if(check_on || (!check_off && drive==1)) m->focus|=XD_DRIVE_ON;
    if(automatic || auto_allowed(&current)) m->focus|=XD_AUTO_SWITCH;
    if(automatic) m->focus|=XD_AUTO_ON;
    if(i==XD_CAR_BIG) snprintf(m->text,sizeof m->text,"%s",drive<0?DASH:drive?"AWD":"RWD");
    else if(i==XD_CAR_FRONT) {
        const char *name=T("Front axle","Eje delantero","Vorderachse","Essieu avant","Asse anteriore",
                "Vooras","Eixo dianteiro","Oś przednia","Передняя ось");
        if(v->valid&(1u<<ACTUAL)) snprintf(m->text,sizeof m->text,"%s: %.0f Nm",name,v->value[ACTUAL]);
        else snprintf(m->text,sizeof m->text,"%s: " DASH,name);
    } else snprintf(m->text,sizeof m->text,"%s",
        drive==1?T("All-wheel drive","Tracción total","Allradantrieb","Transmission intégrale","Trazione integrale",
                "Vierwielaandrijving","Tração integral","Napęd na cztery koła","Полный привод"):
        drive==0?T("Rear-wheel drive","Tracción trasera","Hinterradantrieb","Propulsion arrière","Trazione posteriore",
                "Achterwielaandrijving","Tração traseira","Napęd na tylne koła","Задний привод"):
        busy || !initialized?T("Reading...","Consultando...","Wird gelesen...","Lecture...","Lettura...",
                "Lezen...","A ler...","Odczyt...","Чтение..."):
        action==DO_NOTHING?toggle_label():
        current.clutch>=0 && !forced?clutch_label(current.clutch,current.clutch>=16):
        !current.dsc_id?T("No answer from the car","El coche no responde","Keine Antwort vom Auto","Pas de réponse de la voiture","Nessuna risposta dall'auto",
                "Geen antwoord van de auto","Sem resposta do carro","Brak odpowiedzi auta","Нет ответа от машины"):"");
}

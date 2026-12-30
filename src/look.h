/* The name of a page and how a row of it is drawn full screen. With the lock held. */
static const char *page_title(int page)
{
    return page==XD_VTG?T("VTG details","Datos VTG","VTG-Daten","Données VTG","Dati VTG",
                "VTG-gegevens","Dados VTG","Dane VTG","Данные VTG"):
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

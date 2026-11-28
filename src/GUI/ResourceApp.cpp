#include "ResourceApp.h"
#include "ResourceFrame.h"

bool ResourceApp::OnInit()
{
    SetAppearance(Appearance::System);
    ResourceFrame* frame = new ResourceFrame();
    frame->Show(true);
    return true;
}

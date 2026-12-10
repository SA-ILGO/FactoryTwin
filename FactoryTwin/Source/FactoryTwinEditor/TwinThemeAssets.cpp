#include "TwinThemeAssets.h"
#include "../FactoryTwin/TwinPalette.h"
#include "../FactoryTwin/FactoryTypes.h"
#include "../FactoryTwin/TwinPanelWidget.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/NamedSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "MaterialEditingLibrary.h"
#include "Engine/DataTable.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Editor.h"

namespace
{
bool bSuccess = true;
const FString UiDir = TEXT("/Game/UI/Twin/");
UFont* ThemeFont=nullptr;
UTexture2D* BadgeFillTexture=nullptr;

bool Save(UObject* Asset)
{
    UPackage* Package = Asset->GetOutermost();
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    const bool bSaved = UPackage::SavePackage(Package, Asset,
        *FPackageName::LongPackageNameToFilename(Package->GetName(), Asset->IsA<UWorld>() ? FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension()), Args);
    bSuccess &= bSaved;
    if(!bSaved) UE_LOG(LogTemp,Error,TEXT("GT25: Could not save %s"),*Package->GetName());
    return bSaved;
}

void MakeFont()
{
    const TCHAR* FontPath=TEXT("/Game/UI/Fonts/F_Pretendard");
    ThemeFont=LoadObject<UFont>(nullptr,FontPath);
    if(!ThemeFont)
    {
        UPackage* P=CreatePackage(FontPath);ThemeFont=NewObject<UFont>(P,TEXT("F_Pretendard"),RF_Public|RF_Standalone);FAssetRegistryModule::AssetCreated(ThemeFont);
    }
    ThemeFont->AddToRoot();ThemeFont->FontCacheType=EFontCacheType::Runtime;ThemeFont->CompositeFont.DefaultTypeface.Fonts.Reset();
    for(const TCHAR* Weight:{TEXT("Light"),TEXT("Regular"),TEXT("SemiBold"),TEXT("Bold")})
    {
        const FString Name=FString(TEXT("Pretendard_"))+Weight;
        const FString PackagePath=FString(TEXT("/Game/UI/Fonts/"))+Name;
        UFontFace* Face=LoadObject<UFontFace>(nullptr,*PackagePath);
        if(!Face)
        {
            UPackage* P=CreatePackage(*PackagePath);Face=NewObject<UFontFace>(P,*Name,RF_Public|RF_Standalone);FAssetRegistryModule::AssetCreated(Face);
        }
        const FString Filename=FPaths::ProjectContentDir()/TEXT("UI/Fonts/Source")/(FString(TEXT("Pretendard-"))+Weight+TEXT(".otf"));
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*Filename)) {UE_LOG(LogTemp,Error,TEXT("Missing font: %s"),*Filename);bSuccess=false;continue;}
        Face->SourceFilename=Filename;Face->Hinting=EFontHinting::AutoLight;Face->LoadingPolicy=EFontLoadingPolicy::Inline;Face->LayoutMethod=EFontLayoutMethod::Metrics;
        Face->FontFaceData->SetData(MoveTemp(Data));Face->CacheSubFaces();Save(Face);
        FTypefaceEntry Entry;Entry.Name=Weight;Entry.Font=FFontData(Face);ThemeFont->CompositeFont.DefaultTypeface.Fonts.Add(Entry);
    }
    Save(ThemeFont);
}

void MakeBadgeFill()
{
    const TCHAR* Path=TEXT("/Game/UI/Twin/Textures/T_StateBadgeFill");
    BadgeFillTexture=LoadObject<UTexture2D>(nullptr,Path);
    if(!BadgeFillTexture)
    {
        UPackage* P=CreatePackage(Path);BadgeFillTexture=NewObject<UTexture2D>(P,TEXT("T_StateBadgeFill"),RF_Public|RF_Standalone);FAssetRegistryModule::AssetCreated(BadgeFillTexture);
    }
    // White RGB even outside the alpha mask avoids a dark fringe at rounded edges.
    TArray<FColor> Pixels;Pixels.SetNum(64*64);
    for(int32 Y=0;Y<64;++Y) for(int32 X=0;X<64;++X)
    {
        FVector2D Q(FMath::Abs(X+.5f-32.f)-12.f,FMath::Abs(Y+.5f-32.f)-12.f);
        float D=FVector2D(FMath::Max(Q.X,0.),FMath::Max(Q.Y,0.)).Size()+FMath::Min(FMath::Max(Q.X,Q.Y),0.)-20.f;
        Pixels[Y*64+X]=FColor(255,255,255,FMath::RoundToInt(255.f*FMath::Clamp(.5f-D,0.f,1.f)));
    }
    BadgeFillTexture->Source.Init(64,64,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(Pixels.GetData()));
    BadgeFillTexture->CompressionSettings=TC_EditorIcon;BadgeFillTexture->LODGroup=TEXTUREGROUP_UI;BadgeFillTexture->MipGenSettings=TMGS_NoMipmaps;BadgeFillTexture->SRGB=true;BadgeFillTexture->NeverStream=true;
    BadgeFillTexture->PostEditChange();Save(BadgeFillTexture);
}

UWidgetBlueprint* BP(const TCHAR* Name)
{
    return LoadObject<UWidgetBlueprint>(nullptr, *(UiDir + Name));
}

template<class T> T* New(UWidgetTree* Tree, const TCHAR* Name)
{
    return Tree->ConstructWidget<T>(T::StaticClass(), MakeUniqueObjectName(Tree, T::StaticClass(), FName(Name)));
}

template<class T> T* Keep(UWidgetTree* Tree, const TCHAR* Name)
{
    if (T* Existing = FindObject<T>(Tree, Name)) { Existing->RemoveFromParent(); return Existing; }
    T* W = Tree->ConstructWidget<T>(T::StaticClass(), FName(Name));
    W->bIsVariable = true;
    return W;
}

void TextStyle(UTextBlock* T, int32 Size, FLinearColor Color, FName Weight = TEXT("Regular"))
{
    FSlateFontInfo Font = T->GetFont(); Font.Size = Size; Font.TypefaceFontName = Weight;
    if(ThemeFont) Font.FontObject=ThemeFont;
    T->SetFont(Font); T->SetColorAndOpacity(FSlateColor(Color));
    T->SetVisibility(ESlateVisibility::HitTestInvisible);
}

UTextBlock* Text(UWidgetTree* Tree, const TCHAR* Value, int32 Size = 11, FLinearColor Color = TwinPalette::TextSub(), FName Weight = TEXT("Regular"))
{
    UTextBlock* T = New<UTextBlock>(Tree, TEXT("GT25_Text"));
    T->SetText(FText::FromString(Value)); TextStyle(T, Size, Color, Weight); return T;
}

void Rounded(UBorder* B, float Radius, FLinearColor Bg, FLinearColor Outline = FLinearColor::Transparent, float Width = 0.f)
{
    if(BadgeFillTexture && Radius==10.f && Width==0.f)
    {
        FSlateBrush Brush;Brush.SetResourceObject(BadgeFillTexture);Brush.ImageSize=FVector2D(32,32);Brush.DrawAs=ESlateBrushDrawType::Box;Brush.Margin=FMargin(.375f);B->SetBrush(Brush);
    }
    else B->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, Radius, Outline, Width));
    B->SetBrushColor(Bg);
}

void Add(UHorizontalBox* Box, UWidget* Child, bool Fill = false, FMargin Padding = FMargin(0))
{
    UHorizontalBoxSlot* S = Box->AddChildToHorizontalBox(Child);
    S->SetVerticalAlignment(VAlign_Center); S->SetPadding(Padding);
    if (Fill) S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
}

void Add(UVerticalBox* Box, UWidget* Child, FMargin Padding = FMargin(0), bool Fill = false)
{
    UVerticalBoxSlot* S = Box->AddChildToVerticalBox(Child); S->SetPadding(Padding);
    if (Fill) S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
}

bool Compile(UWidgetBlueprint* B)
{
    // UE 5.6 requires designer GUIDs even for non-variable source widgets.
    TSet<FName> Names;
    B->WidgetTree->ForEachWidget([&](UWidget* W){ Names.Add(W->GetFName()); });
    TArray<UObject*> SourceObjects; GetObjectsWithOuter(B->WidgetTree,SourceObjects,false);
    for(UObject* O:SourceObjects)
        if(UWidget* W=Cast<UWidget>(O))
            if(!Names.Contains(W->GetFName())) W->Rename(nullptr,GetTransientPackage(),REN_DontCreateRedirectors|REN_DoNotDirty);
    for(auto It=B->WidgetVariableNameToGuidMap.CreateIterator();It;++It) if(!Names.Contains(It.Key())) It.RemoveCurrent();
    for(FName Name:Names) if(!B->WidgetVariableNameToGuidMap.Contains(Name)) B->OnVariableAdded(Name);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(B);
    FKismetEditorUtilities::CompileBlueprint(B);
    if (B->Status == BS_Error) { UE_LOG(LogTemp, Error, TEXT("GT25: Blueprint compile failed: %s"), *B->GetName()); bSuccess = false; return false; }
    return Save(B);
}

void Bind(UWidgetBlueprint* B, UWidget* Widget, FName Property, FName Function)
{
    B->Bindings.RemoveAll([&](const FDelegateEditorBinding& Item){return Item.ObjectName==Widget->GetName() && Item.PropertyName==Property;});
    FDelegateEditorBinding Binding; Binding.ObjectName=Widget->GetName(); Binding.PropertyName=Property; Binding.FunctionName=Function; Binding.Kind=EBindingKind::Function; B->Bindings.Add(Binding);
}

UWidgetBlueprint* MakeGlass()
{
    const FString Path = UiDir + TEXT("WBP_GlassCard");
    UWidgetBlueprint* B = LoadObject<UWidgetBlueprint>(nullptr, *Path);
    if (!B)
    {
        UPackage* P = CreatePackage(*Path);
        B = CastChecked<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(), P, TEXT("WBP_GlassCard"), BPTYPE_Normal, UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
        FAssetRegistryModule::AssetCreated(B);
    }
    UWidgetTree* T = B->WidgetTree;
    UOverlay* O = New<UOverlay>(T, TEXT("GT25_GlassRoot")); T->RootWidget = O;
    O->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    // Flat opaque cards: no background blur, translucency, or drop shadow.
    UBorder* Card = New<UBorder>(T, TEXT("GT25_Card")); Rounded(Card, 5, FLinearColor::White, TwinPalette::Line(), 1); Card->SetPadding(FMargin(0));
    UOverlaySlot* CardSlot = O->AddChildToOverlay(Card); CardSlot->SetHorizontalAlignment(HAlign_Fill); CardSlot->SetVerticalAlignment(VAlign_Fill);
    UNamedSlot* Slot = Keep<UNamedSlot>(T, TEXT("Content")); Slot->SetVisibility(ESlateVisibility::SelfHitTestInvisible); Card->AddChild(Slot);
    Compile(B); return B;
}

void MakeStatus()
{
    UWidgetBlueprint* B = BP(TEXT("WBP_StatusBar")); UWidgetTree* T = B->WidgetTree;
    UTextBlock* Mode = Keep<UTextBlock>(T, TEXT("TxtMode"));
    UTextBlock* Link = Keep<UTextBlock>(T, TEXT("TxtLink"));
    UTextBlock* Relay = Keep<UTextBlock>(T, TEXT("TxtRelay"));
    UTextBlock* Age = Keep<UTextBlock>(T, TEXT("TxtLastReceive"));
    UTextBlock* Clock = Keep<UTextBlock>(T, TEXT("TxtClock"));
    UTextBlock* AlarmText = Keep<UTextBlock>(T, TEXT("TxtAlarm"));
    UBorder* Badge = Keep<UBorder>(T, TEXT("AlarmBadge")); Badge->ClearChildren();
    UBorder* Pad = New<UBorder>(T, TEXT("GT25_StatusPad")); Pad->SetBrushColor(FLinearColor::Transparent); Pad->SetPadding(FMargin(16,0)); T->RootWidget = Pad;
    UHorizontalBox* H = New<UHorizontalBox>(T, TEXT("GT25_Status")); Pad->AddChild(H);
    Add(H, Text(T, TEXT("Factory Twin"), 15, TwinPalette::Text(), TEXT("Bold")));
    Add(H, Text(T, TEXT("."), 15, TwinPalette::Accent(), TEXT("Bold")));
    for (const TCHAR* Label : { TEXT("관제"), TEXT("차체 이력"), TEXT("설정") })
    {
        const bool Active = FString(Label) == TEXT("관제");
        UBorder* Tab = New<UBorder>(T, TEXT("GT25_Tab")); Rounded(Tab, 4, Active ? TwinPalette::Accent() : FLinearColor::Transparent);
        Tab->SetPadding(FMargin(12,6)); Tab->AddChild(Text(T, Label, 12, Active ? FLinearColor::White : TwinPalette::TextSub(), Active ? TEXT("Bold") : TEXT("Regular")));
        Add(H, Tab, false, FMargin(Active ? 20 : 2,0,0,0));
    }
    USpacer* Spacer = New<USpacer>(T, TEXT("GT25_StatusSpacer")); Add(H, Spacer, true);
    for (UTextBlock* Item : {Mode, Link, Relay, Age}) { TextStyle(Item, 11, TwinPalette::TextSub()); Add(H, Item, false, FMargin(0,0,14,0)); }
    Mode->SetText(FText::FromString(TEXT("● SERVER"))); Link->SetText(FText::FromString(TEXT("● 서버 연결"))); Relay->SetText(FText::FromString(TEXT("● 중계 기다리는 중"))); Age->SetText(FText::FromString(TEXT("갱신 대기")));
    Rounded(Badge, 4, TwinPalette::ChipGreyBg()); Badge->SetPadding(FMargin(10,4)); Badge->AddChild(AlarmText);
    TextStyle(AlarmText, 11, TwinPalette::TextSub()); AlarmText->SetText(FText::FromString(TEXT("알림 없음"))); Add(H, Badge);
    TextStyle(Clock, 14, TwinPalette::Text(), TEXT("Bold")); Add(H, Clock, false, FMargin(18,0,0,0));
    Compile(B);
}

void MakeLapCell()
{
    UWidgetBlueprint* B = BP(TEXT("WBP_LapCell")); UWidgetTree* T = B->WidgetTree;
    UBorder* Root = Keep<UBorder>(T, TEXT("CellBorder")); Root->ClearChildren(); Root->SetPadding(FMargin(4,16,0,0)); Rounded(Root, 8, FLinearColor::Transparent); T->RootWidget = Root;
    UTextBlock* Title = Keep<UTextBlock>(T, TEXT("TxtTitle"));
    UTextBlock* Sub = Keep<UTextBlock>(T, TEXT("TxtSub"));
    UImage* Zone = Keep<UImage>(T, TEXT("ZoneBar"));
    UBorder* State = Keep<UBorder>(T, TEXT("StateBadge"));
    UTextBlock* StateText = Keep<UTextBlock>(T, TEXT("TxtState"));
    UTextBlock* Agv = Keep<UTextBlock>(T, TEXT("TxtAgv"));
    UVerticalBox* V = New<UVerticalBox>(T, TEXT("GT25_CellBody")); Root->AddChild(V);
    UHorizontalBox* Top = New<UHorizontalBox>(T, TEXT("GT25_CellTop")); Add(V, Top);
    USizeBox* CircleSize = New<USizeBox>(T, TEXT("GT25_CircleSize")); CircleSize->SetWidthOverride(26); CircleSize->SetHeightOverride(26);
    UBorder* Circle = Keep<UBorder>(T, TEXT("StepCircle")); Rounded(Circle, 13, TwinPalette::StepIdleBg(), TwinPalette::Line(),1); Circle->SetPadding(FMargin(0)); Circle->SetHorizontalAlignment(HAlign_Center); Circle->SetVerticalAlignment(VAlign_Center);
    UTextBlock* No = Keep<UTextBlock>(T, TEXT("TxtStepNo")); TextStyle(No,11,TwinPalette::TextMuted(),TEXT("Bold")); No->SetText(FText::FromString(TEXT("0"))); Circle->AddChild(No); CircleSize->AddChild(Circle); Add(Top,CircleSize);
    TextStyle(Title,13,TwinPalette::Text(),TEXT("Bold")); Add(Top,Title,false,FMargin(8,0,0,0));
    UImage* Line = Keep<UImage>(T,TEXT("StepLine")); FSlateBrush LineBrush; LineBrush.ImageSize=FVector2D(8,2); Line->SetBrush(LineBrush); Line->SetColorAndOpacity(TwinPalette::Line()); Line->SetVisibility(ESlateVisibility::HitTestInvisible); Add(Top,Line,true,FMargin(10,0));
    UHorizontalBox* Bottom=New<UHorizontalBox>(T,TEXT("GT25_CellBottom")); Add(V,Bottom,FMargin(0,8,0,0));
    UTextBlock* Big=Keep<UTextBlock>(T,TEXT("TxtBig")); TextStyle(Big,20,TwinPalette::Accent(),TEXT("Regular")); Big->SetText(FText::FromString(TEXT("—"))); Add(Bottom,Big);
    TextStyle(Sub,11,TwinPalette::TextSub()); Sub->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis); Add(Bottom,Sub,true,FMargin(6,0,0,0));
    // Required legacy bindings are retained under a collapsed container.
    UVerticalBox* Legacy=New<UVerticalBox>(T,TEXT("GT25_Legacy")); Legacy->SetVisibility(ESlateVisibility::Collapsed); Add(V,Legacy);
    Add(Legacy,Zone); State->ClearChildren(); State->AddChild(StateText); Add(Legacy,State); Add(Legacy,Agv);
    Compile(B);
}

void MakeLapFlow()
{
    UWidgetBlueprint* B=BP(TEXT("WBP_LapFlow")); UWidgetTree* T=B->WidgetTree;
    UHorizontalBox* Cells=Keep<UHorizontalBox>(T,TEXT("Cells")); Cells->ClearChildren();
    UTextBlock* Body=Keep<UTextBlock>(T,TEXT("TxtLapBody")); UTextBlock* Step=Keep<UTextBlock>(T,TEXT("TxtLapStep")); UProgressBar* Progress=Keep<UProgressBar>(T,TEXT("LapProgress"));
    UHorizontalBox* H=New<UHorizontalBox>(T,TEXT("GT25_FlowRoot")); T->RootWidget=H;
    USizeBox* Size=New<USizeBox>(T,TEXT("GT25_SummarySize")); Size->SetWidthOverride(220); Add(H,Size);
    UBorder* Pad=New<UBorder>(T,TEXT("GT25_SummaryPad")); Pad->SetBrushColor(FLinearColor::Transparent); Pad->SetPadding(FMargin(20,12)); Size->AddChild(Pad);
    UVerticalBox* V=New<UVerticalBox>(T,TEXT("GT25_Summary")); Pad->AddChild(V);
    Add(V,Text(T,TEXT("이번 바퀴 · 현재 차체"),11)); TextStyle(Body,20,TwinPalette::Text(),TEXT("Bold")); Add(V,Body,FMargin(0,3,0,4));
    UHorizontalBox* P=New<UHorizontalBox>(T,TEXT("GT25_ProgressRow")); Add(V,P);
    USizeBox* PS=New<USizeBox>(T,TEXT("GT25_ProgressSize")); PS->SetHeightOverride(4); PS->AddChild(Progress); Progress->SetFillColorAndOpacity(TwinPalette::Accent()); Add(P,PS,true);
    TextStyle(Step,10,TwinPalette::TextSub()); Add(P,Step,false,FMargin(8,0,0,0));
    USizeBox* SepSize=New<USizeBox>(T,TEXT("GT25_SeparatorSize")); SepSize->SetWidthOverride(1); SepSize->SetHeightOverride(64);
    UImage* Sep=New<UImage>(T,TEXT("GT25_Separator")); Sep->SetColorAndOpacity(TwinPalette::Line()); SepSize->AddChild(Sep); Add(H,SepSize);
    Add(H,Cells,true,FMargin(16,0,16,0));
    // Fill the strip height; individual cells provide their own top padding.
    CastChecked<UHorizontalBoxSlot>(Cells->Slot)->SetVerticalAlignment(VAlign_Fill);
    Compile(B);
}

void MakeCommands()
{
    UWidgetBlueprint* B=BP(TEXT("WBP_CommandBar")); UWidgetTree* T=B->WidgetTree;
    UButton* Stop=Keep<UButton>(T,TEXT("BtnStop")); UButton* Seen=Keep<UButton>(T,TEXT("BtnSeen"));
    UTextBlock* StopReason=Keep<UTextBlock>(T,TEXT("TxtStopReason")); UTextBlock* SeenReason=Keep<UTextBlock>(T,TEXT("TxtSeenReason"));
    UVerticalBox* V=New<UVerticalBox>(T,TEXT("GT25_Commands")); T->RootWidget=V; Add(V,Text(T,TEXT("요청"),12,TwinPalette::Text(),TEXT("Bold")),FMargin(0,4,0,6));
    const FSlateBrush Disabled=FSlateRoundedBoxBrush(TwinPalette::Hex(TEXT("F8FAFC")),4.f,TwinPalette::Line(),1.f);
    int32 I=0;
    for (UButton* Btn : {Stop,Seen})
    {
        const bool Primary=I++==0; Btn->ClearChildren();
        FButtonStyle Style=Btn->GetStyle();
        Style.SetNormal(FSlateRoundedBoxBrush(Primary?TwinPalette::Accent():FLinearColor::White,4.f,TwinPalette::Line(),Primary?0.f:1.f));
        Style.SetHovered(FSlateRoundedBoxBrush(Primary?TwinPalette::AccentText():TwinPalette::StepIdleBg(),4.f));
        Style.SetPressed(FSlateRoundedBoxBrush(Primary?TwinPalette::Hex(TEXT("1E40AF")):TwinPalette::Selected(),4.f));
        Style.SetDisabled(Disabled); Style.NormalPadding=FMargin(12,7); Style.PressedPadding=FMargin(12,7); Btn->SetStyle(Style);
        UTextBlock* Label=Keep<UTextBlock>(T,Primary?TEXT("TxtStop"):TEXT("TxtSeen")); Label->SetText(FText::FromString(Primary?TEXT("정지 요청"):TEXT("이상 봤다"))); TextStyle(Label,13,TwinPalette::TextMuted(),TEXT("Bold")); Btn->AddChild(Label); Add(V,Btn);
        UTextBlock* Reason=Primary?StopReason:SeenReason; TextStyle(Reason,11,TwinPalette::TextSub()); Reason->SetAutoWrapText(true); Add(V,Reason,FMargin(0,4,0,7));
    }
    Compile(B);
}

void CleanScroll(UScrollBox* Scroll);

void StylePanel(UWidgetBlueprint* B)
{
    B->WidgetTree->ForEachWidget([B](UWidget* W)
    {
        if (UTextBlock* T=Cast<UTextBlock>(W))
        {
            const FString N=T->GetName();
            const bool Title=N==TEXT("TxtTitle") || N==TEXT("TxtHeader");
            TextStyle(T,Title?14:((B->GetName()==TEXT("WBP_BodyRow") || B->GetName()==TEXT("WBP_AlarmRow"))?12:11),Title?TwinPalette::Text():TwinPalette::TextSub(),Title?TEXT("Bold"):TEXT("Regular"));
            if (N==TEXT("TxtEmpty")) TextStyle(T,11,TwinPalette::TextMuted());
        }
        if (UBorder* Border=Cast<UBorder>(W))
        {
            const FString N=Border->GetName();
            if (N.Contains(TEXT("Badge"))) { Rounded(Border,10,TwinPalette::ChipGreyBg()); Border->SetPadding(FMargin(10,4)); }
            else if (N==TEXT("RowBorder")) { Rounded(Border,8,FLinearColor::White); if(B->GetName()==TEXT("WBP_BodyRow")) Border->SetPadding(FMargin(6,4)); }
            else if (N!=TEXT("SeverityBar")) Border->SetBrushColor(FLinearColor::Transparent);
        }
        if (UScrollBox* Scroll=Cast<UScrollBox>(W)) { CleanScroll(Scroll); Scroll->SetScrollbarThickness(FVector2D(3,3)); Scroll->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible); }
        if(UButton* Button=Cast<UButton>(W))
        {
            if(Button->GetName()==TEXT("RowButton"))
            {
                FButtonStyle Style=Button->GetStyle(); Style.SetNormal(FSlateColorBrush(FLinearColor::White)); Style.SetHovered(FSlateColorBrush(TwinPalette::StepIdleBg())); Style.SetPressed(FSlateColorBrush(TwinPalette::Selected())); Style.NormalPadding=FMargin(10,8); Style.PressedPadding=FMargin(10,8); Button->SetStyle(Style);
            }
        }
        if(UImage* Chip=Cast<UImage>(W))
        {
            if(Chip->GetName()==TEXT("ZoneChip"))
                if(USizeBox* Size=Cast<USizeBox>(Chip->GetParent())) {Size->SetWidthOverride(10);Size->SetHeightOverride(10);}
            if(Chip->GetName()==TEXT("SelectBar")) { FSlateBrush Brush=Chip->GetBrush();Brush.ImageSize=FVector2D(3,14);Chip->SetBrush(Brush); }
        }
    });
    if(B->GetName()==TEXT("WBP_EntityRow"))
    {
        if(UWidget* State=B->WidgetTree->FindWidget(TEXT("TxtState"))) Bind(B,State,TEXT("ColorAndOpacity"),TEXT("GetStateBadgeTextColor"));
        if(UTextBlock* Title=Cast<UTextBlock>(B->WidgetTree->FindWidget(TEXT("TxtTitle")))) TextStyle(Title,12,TwinPalette::Text());
    }
    if(B->GetName()==TEXT("WBP_WorldBadge"))
    {
        if(UBorder* Badge=Cast<UBorder>(B->WidgetTree->FindWidget(TEXT("BadgeBorder")))) { Rounded(Badge,4,FLinearColor::White); Badge->SetPadding(FMargin(8,3)); }
        if(UTextBlock* Title=Cast<UTextBlock>(B->WidgetTree->FindWidget(TEXT("TxtBadge")))) TextStyle(Title,12,TwinPalette::Text());
    }
    Compile(B);
}

UUserWidget* FindPanel(UWidgetBlueprint* Root, const TCHAR* ClassPrefix);

void MakeEventRow()
{
    UWidgetBlueprint* B=BP(TEXT("WBP_EventRow"));UWidgetTree* T=B->WidgetTree;
    UTextBlock* Time=Keep<UTextBlock>(T,TEXT("TxtTime"));UTextBlock* Target=Keep<UTextBlock>(T,TEXT("TxtTarget"));UTextBlock* Message=Keep<UTextBlock>(T,TEXT("TxtText"));
    UBorder* Root=New<UBorder>(T,TEXT("GT25_EventRow"));Root->SetBrushColor(FLinearColor::Transparent);Root->SetPadding(FMargin(0,6));T->RootWidget=Root;
    UHorizontalBox* H=New<UHorizontalBox>(T,TEXT("GT25_EventColumns"));Root->AddChild(H);
    for(UTextBlock* Text:{Time,Target})
    {
        TextStyle(Text,12,Text==Time?TwinPalette::TextSub():TwinPalette::Text(),Text==Time?TEXT("Regular"):TEXT("SemiBold"));USizeBox* Size=New<USizeBox>(T,TEXT("GT25_EventColumn"));Size->SetWidthOverride(Text==Time?88:92);Size->AddChild(Text);Text->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);Add(H,Size,false,FMargin(0,0,28,0));
    }
    TextStyle(Message,12,TwinPalette::Text());Message->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);Add(H,Message,true);
    Compile(B);
}

void MakeAlarmRow()
{
    // A two-line alarm remains readable after allocating more width to events and bodies.
    UWidgetBlueprint* B=BP(TEXT("WBP_AlarmRow"));UWidgetTree* T=B->WidgetTree;
    UTextBlock* Time=Keep<UTextBlock>(T,TEXT("TxtTime"));UTextBlock* Target=Keep<UTextBlock>(T,TEXT("TxtTarget"));
    UTextBlock* Message=Keep<UTextBlock>(T,TEXT("TxtMessage"));UTextBlock* Stage=Keep<UTextBlock>(T,TEXT("TxtStage"));
    UBorder* Severity=Keep<UBorder>(T,TEXT("SeverityBar"));UBorder* Root=Keep<UBorder>(T,TEXT("RowBorder"));Root->ClearChildren();Rounded(Root,4,FLinearColor::White);Root->SetPadding(FMargin(0));T->RootWidget=Root;
    UHorizontalBox* H=New<UHorizontalBox>(T,TEXT("GT25_AlarmRow"));Root->AddChild(H);
    USizeBox* Stripe=New<USizeBox>(T,TEXT("GT25_AlarmSeverity"));Stripe->SetWidthOverride(3);Stripe->AddChild(Severity);Add(H,Stripe);CastChecked<UHorizontalBoxSlot>(Stripe->Slot)->SetVerticalAlignment(VAlign_Fill);
    UBorder* Pad=New<UBorder>(T,TEXT("GT25_AlarmContentPadding"));Pad->SetBrushColor(FLinearColor::Transparent);Pad->SetPadding(FMargin(12,8));Add(H,Pad,true);
    UVerticalBox* V=New<UVerticalBox>(T,TEXT("GT25_AlarmContent"));Pad->AddChild(V);UHorizontalBox* Top=New<UHorizontalBox>(T,TEXT("GT25_AlarmMetadata"));Add(V,Top);
    TextStyle(Time,11,TwinPalette::TextSub());Add(Top,Time,false,FMargin(0,0,20,0));TextStyle(Target,11,TwinPalette::Text(),TEXT("SemiBold"));Add(Top,Target,true);
    TextStyle(Stage,11,TwinPalette::TextSub());Add(Top,Stage,false,FMargin(12,0,0,0));
    TextStyle(Message,12,TwinPalette::Text());Message->SetAutoWrapText(true);Add(V,Message,FMargin(0,7,0,0));
    Compile(B);
}

void MakeDetailRow()
{
    UWidgetBlueprint* B=BP(TEXT("WBP_DetailRow"));UWidgetTree* T=B->WidgetTree;
    UTextBlock* Label=Keep<UTextBlock>(T,TEXT("TxtLabel"));UTextBlock* Value=Keep<UTextBlock>(T,TEXT("TxtValue"));
    UBorder* Root=New<UBorder>(T,TEXT("GT25_DetailRow"));Root->SetBrushColor(FLinearColor::Transparent);Root->SetPadding(FMargin(0,4));T->RootWidget=Root;
    UHorizontalBox* H=New<UHorizontalBox>(T,TEXT("GT25_DetailColumns"));Root->AddChild(H);
    USizeBox* LabelSize=New<USizeBox>(T,TEXT("GT25_DetailLabelSize"));LabelSize->SetWidthOverride(100);LabelSize->AddChild(Label);TextStyle(Label,12,TwinPalette::TextSub());Add(H,LabelSize);
    TextStyle(Value,12,TwinPalette::Text());Value->SetAutoWrapText(true);Add(H,Value,true,FMargin(8,0,0,0));
    Compile(B);
}

void MakeBodyRow()
{
    UWidgetBlueprint* B=BP(TEXT("WBP_BodyRow"));UWidgetTree* T=B->WidgetTree;
    UTextBlock* Title=Keep<UTextBlock>(T,TEXT("TxtBody"));UTextBlock* State=Keep<UTextBlock>(T,TEXT("TxtState"));
    UBorder* Root=Keep<UBorder>(T,TEXT("RowBorder"));Root->ClearChildren();Root->SetBrush(FSlateColorBrush(FLinearColor::White));Root->SetBrushColor(FLinearColor::White);Root->SetPadding(FMargin(8,7));T->RootWidget=Root;
    UHorizontalBox* H=New<UHorizontalBox>(T,TEXT("GT25_BodyRow"));Root->AddChild(H);
    TextStyle(Title,12,TwinPalette::Text());Add(H,Title,true,FMargin(0,0,12,0));
    UBorder* Badge=Keep<UBorder>(T,TEXT("StateBadge"));Badge->ClearChildren();Rounded(Badge,10,TwinPalette::ChipGreyBg());Badge->SetPadding(FMargin(10,4));
    TextStyle(State,11,TwinPalette::TextSub());Badge->AddChild(State);Add(H,Badge);
    Compile(B);
}

void CleanScroll(UScrollBox* Scroll)
{
    FScrollBoxStyle Style=Scroll->GetWidgetStyle();
    FSlateBrush Empty; Empty.DrawAs=ESlateBrushDrawType::NoDrawType;
    Style.SetTopShadowBrush(Empty); Style.SetBottomShadowBrush(Empty);
    Style.SetLeftShadowBrush(Empty); Style.SetRightShadowBrush(Empty);
    Scroll->SetWidgetStyle(Style);
}

void MakeBodyListPanel()
{
    UWidgetBlueprint* B=BP(TEXT("WBP_BodyList"));UWidgetTree* T=B->WidgetTree;
    UTextBlock* Header=Keep<UTextBlock>(T,TEXT("TxtHeader"));UTextBlock* Empty=Keep<UTextBlock>(T,TEXT("TxtEmpty"));
    UVerticalBox* Rows=Keep<UVerticalBox>(T,TEXT("BodyRows"));
    UVerticalBox* V=New<UVerticalBox>(T,TEXT("GT25_BodyHistory"));T->RootWidget=V;
    UHorizontalBox* Heading=New<UHorizontalBox>(T,TEXT("GT25_BodyHeading"));Add(V,Heading,FMargin(0,0,0,12));
    TextStyle(Header,14,TwinPalette::Text(),TEXT("SemiBold"));Add(Heading,Header,true);Add(Heading,Text(T,TEXT("최근 순"),10));
    UScrollBox* Scroll=New<UScrollBox>(T,TEXT("GT25_BodyScroll"));CleanScroll(Scroll);Scroll->SetScrollbarThickness(FVector2D(3,3));Scroll->AddChild(Rows);
    Empty->SetText(FText::FromString(TEXT("차체 없음")));TextStyle(Empty,11,TwinPalette::TextSub());Scroll->AddChild(Empty);Add(V,Scroll,FMargin(0),true);
    Compile(B);
}

void MakeListPanels()
{
    // Compact list rows and explicit scrolling keep cards usable at 1280x720.
    {
        UWidgetBlueprint* B=BP(TEXT("WBP_EntityList")); UWidgetTree* T=B->WidgetTree;
        UEditableTextBox* Search=Keep<UEditableTextBox>(T,TEXT("EditableTextBox"));
        UTextBlock* Stations=Keep<UTextBlock>(T,TEXT("TxtStationHeader")); UTextBlock* Agvs=Keep<UTextBlock>(T,TEXT("TxtAgvHeader"));
        UVerticalBox* StationRows=Keep<UVerticalBox>(T,TEXT("StationRows")); UVerticalBox* AgvRows=Keep<UVerticalBox>(T,TEXT("AgvRows"));
        UUserWidget* Bodies=FindPanel(B,TEXT("WBP_BodyList")); if(Bodies) Bodies->RemoveFromParent();
        UVerticalBox* V=New<UVerticalBox>(T,TEXT("GT25_EntityList")); T->RootWidget=V;
        Search->SetHintText(FText::FromString(TEXT("설비 · AGV 검색"))); Add(V,Search,FMargin(0,0,0,20));
        UScrollBox* Scroll=New<UScrollBox>(T,TEXT("GT25_EntityScroll")); CleanScroll(Scroll); Scroll->SetScrollbarThickness(FVector2D(3,3)); Add(V,Scroll,FMargin(0),true);
        UVerticalBox* Sections=New<UVerticalBox>(T,TEXT("GT25_EntitySections"));Scroll->AddChild(Sections);
        TextStyle(Stations,13,TwinPalette::Text(),TEXT("SemiBold")); Add(Sections,Stations,FMargin(0,0,0,12));Add(Sections,StationRows);
        TextStyle(Agvs,13,TwinPalette::Text(),TEXT("SemiBold")); Add(Sections,Agvs,FMargin(0,32,0,12));Add(Sections,AgvRows);
        Compile(B);
    }
    for(bool Alarm : {true,false})
    {
        UWidgetBlueprint* B=BP(Alarm?TEXT("WBP_AlarmList"):TEXT("WBP_EventTicker")); UWidgetTree* T=B->WidgetTree;
        UTextBlock* Header=Keep<UTextBlock>(T,TEXT("TxtHeader")); UTextBlock* Empty=Keep<UTextBlock>(T,TEXT("TxtEmpty"));
        UVerticalBox* Rows=Keep<UVerticalBox>(T,Alarm?TEXT("AlarmRows"):TEXT("EventRows"));
        UVerticalBox* V=New<UVerticalBox>(T,TEXT("GT25_BottomPanel")); T->RootWidget=V;
        UHorizontalBox* H=New<UHorizontalBox>(T,TEXT("GT25_BottomHeading")); Add(V,H,FMargin(0,0,0,12));
        Add(H,Text(T,Alarm?TEXT("알림"):TEXT("최근 이벤트"),14,TwinPalette::Text(),TEXT("Bold")));
        TextStyle(Header,10,TwinPalette::TextSub()); Add(H,Header,false,FMargin(10,0,0,0));
        UOverlay* Body=New<UOverlay>(T,TEXT("GT25_BottomBody")); Add(V,Body,FMargin(0),true);
        UScrollBox* Scroll=New<UScrollBox>(T,TEXT("GT25_BottomScroll")); CleanScroll(Scroll); Scroll->SetScrollbarThickness(FVector2D(3,3)); Scroll->AddChild(Rows);
        UOverlaySlot* S=Body->AddChildToOverlay(Scroll); S->SetHorizontalAlignment(HAlign_Fill); S->SetVerticalAlignment(VAlign_Fill);
        Empty->SetText(FText::FromString(Alarm?TEXT("활성 알림 없음"):TEXT("아직 이벤트 없음"))); TextStyle(Empty,11,TwinPalette::TextMuted());
        UOverlaySlot* E=Body->AddChildToOverlay(Empty); E->SetHorizontalAlignment(HAlign_Center); E->SetVerticalAlignment(VAlign_Center);
        Compile(B);
    }
    {
        UWidgetBlueprint* B=BP(TEXT("WBP_EntityDetail")); UWidgetTree* T=B->WidgetTree;
        UTextBlock* Title=Keep<UTextBlock>(T,TEXT("TxtTitle")); UTextBlock* Subtitle=Keep<UTextBlock>(T,TEXT("TxtSubtitle")); UTextBlock* Empty=Keep<UTextBlock>(T,TEXT("TxtEmpty"));
        UVerticalBox* Rows=Keep<UVerticalBox>(T,TEXT("DetailRows")); UUserWidget* Commands=FindPanel(B,TEXT("WBP_CommandBar")); if(Commands) Commands->RemoveFromParent();
        UVerticalBox* V=New<UVerticalBox>(T,TEXT("GT25_Detail")); T->RootWidget=V;
        TextStyle(Title,16,TwinPalette::Text(),TEXT("Bold")); Add(V,Title);
        TextStyle(Subtitle,10,TwinPalette::TextSub()); Subtitle->SetAutoWrapText(true); Add(V,Subtitle,FMargin(0,4,0,10));
        UHorizontalBox* Battery=Keep<UHorizontalBox>(T,TEXT("BatteryBlocks")); Battery->ClearChildren();
        for(int32 I=0;I<5;++I)
        {
            USizeBox* Size=New<USizeBox>(T,TEXT("GT25_BatterySize")); Size->SetWidthOverride(18);Size->SetHeightOverride(8);
            UBorder* Block=New<UBorder>(T,TEXT("GT25_BatteryBlock"));Rounded(Block,2,TwinPalette::Line());Size->AddChild(Block);Add(Battery,Size,false,FMargin(0,0,3,0));
        }
        UTextBlock* BatteryText=Keep<UTextBlock>(T,TEXT("TxtBattery")); TextStyle(BatteryText,10,TwinPalette::Text()); BatteryText->SetText(FText::FromString(TEXT("배터리 확인 안 됨")));Add(Battery,BatteryText,false,FMargin(5,0,0,0)); Add(V,Battery,FMargin(0,0,0,10));
        UScrollBox* Scroll=New<UScrollBox>(T,TEXT("GT25_DetailScroll")); CleanScroll(Scroll); Scroll->SetScrollbarThickness(FVector2D(3,3)); Scroll->AddChild(Rows); Scroll->AddChild(Empty); Add(V,Scroll,FMargin(0),true);
        TextStyle(Empty,11,TwinPalette::TextMuted()); Empty->SetAutoWrapText(true);
        if(Commands) Add(V,Commands,FMargin(0,24,0,0));
        Compile(B);
    }
}

UUserWidget* FindPanel(UWidgetBlueprint* Root, const TCHAR* ClassPrefix)
{
    UUserWidget* Found=nullptr;
    Root->WidgetTree->ForEachWidget([&](UWidget* W) { if (W->GetClass()->GetName().StartsWith(ClassPrefix)) Found=Cast<UUserWidget>(W); });
    return Found;
}

void MakeRoot(UWidgetBlueprint* Glass)
{
    UWidgetBlueprint* B=BP(TEXT("WBP_TwinRoot")); UWidgetTree* T=B->WidgetTree;
    B->ParentClass=UTwinPanelWidget::StaticClass();
    const TCHAR* Classes[]={TEXT("WBP_StatusBar"),TEXT("WBP_LapFlow"),TEXT("WBP_EntityList"),TEXT("WBP_EntityDetail"),TEXT("WBP_AlarmList"),TEXT("WBP_EventTicker"),TEXT("WBP_BodyList")};
    TArray<UUserWidget*> Panels;
    for (const TCHAR* Class : Classes)
    {
        UUserWidget* P=FindPanel(B,Class);
        if(!P && FString(Class)==TEXT("WBP_BodyList"))
        {
            UWidgetBlueprint* BodyClass=BP(TEXT("WBP_BodyList"));
            P=T->ConstructWidget<UUserWidget>(BodyClass->GeneratedClass.Get(),TEXT("BodyHistory"));
            P->bIsVariable=true;
        }
        if (!P) { UE_LOG(LogTemp,Error,TEXT("GT25: Root missing %s"),Class); bSuccess=false; return; }
        P->RemoveFromParent(); Panels.Add(P);
    }
    UVerticalBox* RightDock = Cast<UVerticalBox>(T->FindWidget(TEXT("RightDock")));
    if (RightDock) { RightDock->RemoveFromParent(); RightDock->ClearChildren(); Add(RightDock, Panels[3],FMargin(0),true); Panels[3]=nullptr; }
    TArray<UButton*> Toggles;
    for (const TCHAR* Name : {TEXT("BtnHideLeft"),TEXT("BtnShowLeft"),TEXT("BtnHideRight"),TEXT("BtnShowRight")})
        if (UButton* Button=Cast<UButton>(T->FindWidget(Name))) { Button->RemoveFromParent(); Toggles.Add(Button); }
    UHorizontalBox* BottomBar=Cast<UHorizontalBox>(T->FindWidget(TEXT("BottomBar")));
    if(BottomBar) { BottomBar->RemoveFromParent(); BottomBar->ClearChildren(); }
    // Reuse the original root Canvas so graph references and selection behavior survive.
    UCanvasPanel* Canvas=Cast<UCanvasPanel>(T->RootWidget);
    if (!Canvas) Canvas=New<UCanvasPanel>(T,TEXT("GT25_Root"));
    Canvas->ClearChildren(); Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible); T->RootWidget=Canvas;
    const FAnchors Anchors[]={FAnchors(0,0,1,0),FAnchors(0,0,1,0),FAnchors(0,0,0,1),FAnchors(1,0,1,1),FAnchors(0,1,0,1),FAnchors(0,1,1,1),FAnchors(1,1,1,1)};
    const FMargin Offsets[]={FMargin(16,16,16,48),FMargin(16,76,16,92),FMargin(16,180,276,248),FMargin(-336,180,320,248),FMargin(16,-236,600,220),FMargin(628,-236,408,220),FMargin(-396,-236,380,220)};
    for(int32 I=0;I<Panels.Num();++I)
    {
        UUserWidget* Card=T->ConstructWidget<UUserWidget>(Glass->GeneratedClass.Get(),MakeUniqueObjectName(T,Glass->GeneratedClass,TEXT("GT25_Glass")));
        UBorder* Padding=New<UBorder>(T,TEXT("GT25_PanelPadding")); Padding->SetBrushColor(FLinearColor::Transparent); Padding->SetPadding(I<2?FMargin(0):(I>=4?FMargin(22,16):FMargin(22,20))); Padding->AddChild(I==3 && RightDock ? static_cast<UWidget*>(RightDock) : static_cast<UWidget*>(Panels[I]));
        Card->SetContentForSlot(TEXT("Content"),Padding);
        if(I==2) Bind(B,Card,TEXT("Visibility"),TEXT("GetLeftCardVisibility"));
        if(I==3) Bind(B,Card,TEXT("Visibility"),TEXT("GetRightCardVisibility"));
        UCanvasPanelSlot* Slot=Canvas->AddChildToCanvas(Card); Slot->SetAnchors(Anchors[I]); Slot->SetOffsets(Offsets[I]); Slot->SetZOrder(1);
    }
    if(BottomBar) { UCanvasPanelSlot* S=Canvas->AddChildToCanvas(BottomBar); BottomBar->SetVisibility(ESlateVisibility::Collapsed); S->SetSize(FVector2D(0,0)); }
    for(int32 I=0;I<Toggles.Num();++I)
    {
        UCanvasPanelSlot* S=Canvas->AddChildToCanvas(Toggles[I]);
        const bool Right=I>=2, Show=I%2==1;
        S->SetAnchors(Right?FAnchors(1,0):FAnchors(0,0)); S->SetOffsets(FMargin(Right?(Show?-24:-360):(Show?4:296),188,20,24)); S->SetZOrder(3);
        if(UTextBlock* Label=Cast<UTextBlock>(Toggles[I]->GetContent())) TextStyle(Label,12,TwinPalette::TextSub());
        FButtonStyle Style=Toggles[I]->GetStyle(); Style.SetNormal(FSlateRoundedBoxBrush(FLinearColor(1,1,1,.8f),6.f)); Style.SetHovered(FSlateRoundedBoxBrush(TwinPalette::Selected(),6.f)); Toggles[I]->SetStyle(Style);
    }
    UUserWidget* Banner=nullptr;
    // A detached banner still exists as a WidgetTree-owned object.
    TArray<UObject*> Owned; GetObjectsWithOuter(T,Owned,false);
    for(UObject* O:Owned) if(O->GetClass()->GetName().StartsWith(TEXT("WBP_ServerBanner"))) { Banner=Cast<UUserWidget>(O); break; }
    if(Banner)
    {
        Banner->RemoveFromParent(); UCanvasPanelSlot* S=Canvas->AddChildToCanvas(Banner); S->SetAnchors(FAnchors(0,0,1,0)); S->SetOffsets(FMargin(16,172,16,24)); S->SetZOrder(10);
    }
    Compile(B);
}

void MakeSelectionHalo()
{
    const TCHAR* Path=TEXT("/Game/Materials/M_SelectionHalo");
    UMaterial* Mat=LoadObject<UMaterial>(nullptr,Path);
    if(!Mat)
    {
        UPackage* Package=CreatePackage(Path);Mat=NewObject<UMaterial>(Package,TEXT("M_SelectionHalo"),RF_Public|RF_Standalone);FAssetRegistryModule::AssetCreated(Mat);
    }
    UMaterialEditingLibrary::DeleteAllMaterialExpressions(Mat);
    Mat->BlendMode=BLEND_Translucent;Mat->SetShadingModel(MSM_Unlit);Mat->TwoSided=true;
    auto* UV=CastChecked<UMaterialExpressionTextureCoordinate>(UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionTextureCoordinate::StaticClass(),-600,200));
    auto* Mask=CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionCustom::StaticClass(),-300,200));
    Mask->Description=TEXT("Soft radial selection halo");Mask->OutputType=CMOT_Float1;
    FCustomInput Input;Input.InputName=TEXT("UV");Input.Input.Expression=UV;Mask->Inputs.Reset();Mask->Inputs.Add(Input);
    Mask->Code=TEXT("float r = length(UV - float2(0.5, 0.5));\nfloat d = r - 0.34;\nfloat core = exp2(-3.0 * pow(d / 0.045, 2.0));\nfloat glow = exp2(-3.0 * pow(d / 0.105, 2.0));\nreturn saturate(core * 0.52 + glow * 0.18);");
    UMaterialEditingLibrary::ConnectMaterialProperty(Mask,TEXT(""),MP_Opacity);
    auto* Color=CastChecked<UMaterialExpressionVectorParameter>(UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionVectorParameter::StaticClass(),-300,0));
    Color->ParameterName=TEXT("HaloColor");Color->DefaultValue=TwinPalette::Hex(TEXT("3B82F6"));
    UMaterialEditingLibrary::ConnectMaterialProperty(Color,TEXT(""),MP_EmissiveColor);
    UMaterialEditingLibrary::RecompileMaterial(Mat);Save(Mat);
}

void LightWorld()
{
    UWorld* World=UEditorLoadingAndSavingUtils::LoadMap(TEXT("/Game/Factory/Level/Factory"));
    if(!World) { bSuccess=false; return; }
    UMaterial* Backdrop=LoadObject<UMaterial>(nullptr,TEXT("/Game/Materials/M_Backdrop"));
    if(!Backdrop)
    {
        UPackage* P=CreatePackage(TEXT("/Game/Materials/M_Backdrop")); Backdrop=NewObject<UMaterial>(P,TEXT("M_Backdrop"),RF_Public|RF_Standalone); FAssetRegistryModule::AssetCreated(Backdrop);
    }
    UMaterialEditingLibrary::DeleteAllMaterialExpressions(Backdrop);
    Backdrop->SetShadingModel(MSM_Unlit);
    UMaterialExpressionConstant3Vector* Color=CastChecked<UMaterialExpressionConstant3Vector>(UMaterialEditingLibrary::CreateMaterialExpression(Backdrop,UMaterialExpressionConstant3Vector::StaticClass(),-200,0)); Color->Constant=TwinPalette::ScreenBg();
    UMaterialEditingLibrary::ConnectMaterialProperty(Color,TEXT(""),MP_EmissiveColor); UMaterialEditingLibrary::RecompileMaterial(Backdrop); Save(Backdrop);
    AStaticMeshActor* Plane=nullptr;
    for(TActorIterator<AStaticMeshActor> It(World);It;++It) if(It->GetActorLabel()==TEXT("GT25_Backdrop")) Plane=*It;
    if(!Plane) { Plane=World->SpawnActor<AStaticMeshActor>(); Plane->SetActorLabel(TEXT("GT25_Backdrop")); }
    Plane->SetActorLocation(FVector(0,0,-2)); Plane->SetActorScale3D(FVector(200,200,1));
    Plane->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane"))); Plane->GetStaticMeshComponent()->SetMaterial(0,Backdrop); Plane->GetStaticMeshComponent()->SetCastShadow(false); Plane->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
        if(It->GetActorLabel()==TEXT("Floor")) { It->GetStaticMeshComponent()->SetMaterial(0,Backdrop); It->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
    ADirectionalLight* Sun=nullptr; ASkyLight* Sky=nullptr; APostProcessVolume* Post=nullptr;
    for(TActorIterator<AActor> It(World);It;++It)
    {
        if(ADirectionalLight* D=Cast<ADirectionalLight>(*It)) { if(!Sun) Sun=D; else D->GetLightComponent()->SetIntensity(0); }
        if(ASkyLight* S=Cast<ASkyLight>(*It)) if(!Sky) Sky=S;
        if(APostProcessVolume* P=Cast<APostProcessVolume>(*It)) if(!Post) Post=P;
    }
    if(!Sun) Sun=World->SpawnActor<ADirectionalLight>(); Sun->SetActorRotation(FRotator(-50,30,0)); Sun->GetComponent()->SetIntensity(4); Sun->GetComponent()->SetLightColor(FLinearColor::White); Sun->GetComponent()->LightSourceAngle=4;
    if(!Sky) Sky=World->SpawnActor<ASkyLight>(); Sky->GetLightComponent()->SetIntensity(1.5f); Sky->GetLightComponent()->SetRealTimeCaptureEnabled(true);
    if(!Post) Post=World->SpawnActor<APostProcessVolume>(); Post->bUnbound=true;
    FPostProcessSettings& P=Post->Settings;
    P.bOverride_AutoExposureMethod=true; P.AutoExposureMethod=AEM_Manual; P.bOverride_AutoExposureApplyPhysicalCameraExposure=true; P.AutoExposureApplyPhysicalCameraExposure=false; P.bOverride_AutoExposureBias=true; P.AutoExposureBias=1;
    P.bOverride_BloomIntensity=true; P.BloomIntensity=.2; P.bOverride_VignetteIntensity=true; P.VignetteIntensity=0; P.bOverride_AmbientOcclusionIntensity=true; P.AmbientOcclusionIntensity=.5;
    for(TActorIterator<ACameraActor> It(World);It;++It)
        if(It->GetActorLabel()==TEXT("Cam_Overview")) { It->SetActorLocation(FVector(195,-560,550)); It->SetActorRotation(FRotator(-34.5,90,0)); It->GetCameraComponent()->SetFieldOfView(55); It->GetCameraComponent()->bConstrainAspectRatio=false; }
    Save(World);


}
}

bool ApplyTwinLightTheme()
{
    MakeFont();
    MakeBadgeFill();
    UWidgetBlueprint* Glass=MakeGlass();
    MakeStatus(); MakeLapCell(); MakeLapFlow(); MakeCommands();
    for(const TCHAR* Name:{TEXT("WBP_EntityList"),TEXT("WBP_EntityRow"),TEXT("WBP_EntityDetail"),TEXT("WBP_BodyList"),TEXT("WBP_BodyRow"),TEXT("WBP_AlarmList"),TEXT("WBP_AlarmRow"),TEXT("WBP_EventTicker"),TEXT("WBP_EventRow"),TEXT("WBP_DetailRow"),TEXT("WBP_WorldBadge")}) StylePanel(BP(Name));
    MakeAlarmRow(); MakeBodyRow(); MakeBodyListPanel(); MakeDetailRow(); MakeListPanels(); MakeEventRow(); MakeRoot(Glass); MakeSelectionHalo(); LightWorld();
    return bSuccess;
}

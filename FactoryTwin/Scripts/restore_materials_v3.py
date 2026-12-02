# FactoryTwin 메테리얼 원래대로 (FBX를 처음 가져왔을 때 모습으로 되돌림)
# 처음 가져올 때 자동 변환 그래프(MF_PhongToMetalRoughness)가 내던 값과 같은 값을 직접 넣습니다:
#   BaseColor = 블렌더 색, Metallic = 0, Specular = 색 평균 x 0.25, Roughness = Phong 변환값. 반투명도 모두 불투명(처음 상태).
# 실행: Tools > Execute Python Script... 에서 이 파일 선택
import unreal
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
# 이름: (BaseColor 선형값, Specular, Roughness)
P = {
    'M_AGV_Batt_dark': ([0.8, 0.8, 0.8], 0.2, 0.5217),
    'M_AGV_Batt_foam': ([0.8, 0.8, 0.8], 0.2, 0.5217),
    'M_AGV_Batt_green': ([0.8, 0.8, 0.8], 0.2, 0.5217),
    'M_AGV_Batt_metal': ([0.8, 0.8, 0.8], 0.2, 0.5217),
    'M_AGV_Batt_white': ([0.8, 0.8, 0.8], 0.2, 0.5217),
    'M_AGV_D_Latch_Orange': ([0.95, 0.45, 0.12], 0.12667, 0.5217),
    'M_AGV_J_Body_Black': ([0.018, 0.018, 0.02], 0.00467, 0.499),
    'M_AGV_J_Dark': ([0.005, 0.005, 0.006], 0.00133, 0.445),
    'M_AGV_J_OLED': ([0.6, 0.8, 1.0], 0.2, 0.5217),
    'M_AGV_J_Ribbon': ([0.8, 0.8, 0.8], 0.2, 0.5774),
    'M_AGV_J_Silver': ([0.7, 0.7, 0.72], 0.17667, 0.445),
    'M_AGV_J_Track_Rubber': ([0.025, 0.025, 0.025], 0.00625, 0.7598),
    'M_AGV_J_Wheel_Face': ([0.75, 0.75, 0.75], 0.1875, 0.479),
    'M_AGV_J_Wheel_Gray': ([0.32, 0.33, 0.35], 0.08333, 0.5774),
    'M_Car_Car_Blue': ([0.08, 0.25, 0.75], 0.09, 0.5217),
    'M_Car_Car_Gray': ([0.55, 0.55, 0.55], 0.1375, 0.5217),
    'M_Car_Car_Red': ([0.8, 0.05, 0.05], 0.075, 0.5217),
    'M_Car_Car_SUV_Cladding': ([0.05, 0.05, 0.05], 0.0125, 0.7598),
    'M_Car_D_Glass': ([0.15, 0.22, 0.25], 0.05167, 0.4051),
    'M_Elec_Lens': ([0.01, 0.01, 0.015], 0.00292, 0.394),
    'M_Elec_PCB': ([0.02, 0.18, 0.06], 0.02167, 0.5217),
    'M_Elec_RC522_Blue': ([0.02, 0.08, 0.35], 0.0375, 0.5217),
    'M_Map_Line_Black': ([0.01096, 0.01161, 0.01298], 0.00296, 0.5774),
    'M_Map_Mat_White': ([0.90466, 0.90466, 0.88792], 0.22477, 0.7598),
    'M_Map_Zone_0_Start_Yellow': ([0.87137, 0.68669, 0.0648], 0.13524, 0.7598),
    'M_Map_Zone_1_P1_Press_Orange': ([0.85499, 0.30054, 0.09759], 0.10443, 0.7598),
    'M_Map_Zone_2_P2_Body_Green': ([0.14996, 0.521, 0.29614], 0.08059, 0.7598),
    'M_Map_Zone_3_P3_Paint_Purple': ([0.10702, 0.04667, 0.33245], 0.04051, 0.7598),
    'M_Map_Zone_4_P4_Assembly_Blue': ([0.02732, 0.12744, 0.57758], 0.06103, 0.7598),
    'M_Map_Zone_5_Inspection_Red': ([0.66539, 0.08022, 0.04817], 0.06615, 0.7598),
    'M_Station_LampCap': ([0.95, 0.95, 0.95], 0.2375, 0.445),
    'M_Station_PLA_White': ([0.8, 0.8, 0.78], 0.19833, 0.5476),
    'M_Station_PiLid_Translucent': ([0.9, 0.9, 0.92], 0.22667, 0.445),
}
def rebuild(mat, base, spec, rough):
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    y = 0
    def node(cls, name, val, prop):
        nonlocal y
        n = mel.create_material_expression(mat, cls, -400, y); y += 150
        n.set_editor_property('parameter_name', name)
        n.set_editor_property('default_value', val)
        mel.connect_material_property(n, '', prop)
    node(unreal.MaterialExpressionVectorParameter, 'BaseColor', unreal.LinearColor(base[0], base[1], base[2], 1.0), unreal.MaterialProperty.MP_BASE_COLOR)
    node(unreal.MaterialExpressionScalarParameter, 'Metallic', 0.0, unreal.MaterialProperty.MP_METALLIC)
    node(unreal.MaterialExpressionScalarParameter, 'Specular', float(spec), unreal.MaterialProperty.MP_SPECULAR)
    node(unreal.MaterialExpressionScalarParameter, 'Roughness', float(rough), unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
done = []
for path in eal.list_assets('/Game/Factory/Models', recursive=True, include_folder=False):
    if '/V1/' in path:
        continue
    name = path.split('.')[-1]
    if name in P:
        mat = eal.load_asset(path)
        if isinstance(mat, unreal.Material):
            rebuild(mat, *P[name]); eal.save_loaded_asset(mat); done.append(name)
unreal.log('FactoryTwin 메테리얼 원래대로: %d개 -> %s' % (len(done), ', '.join(done)))

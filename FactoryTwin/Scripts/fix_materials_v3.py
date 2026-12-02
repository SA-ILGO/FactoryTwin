# FactoryTwin 메테리얼 정리 (v3 가져온 메테리얼 -> 깔끔한 PBR 노드 + 추천 색)
# 실행: 언리얼 Tools > Execute Python Script... 에서 이 파일 선택
# 다시 실행해도 됩니다(덮어씀). V1 폴더는 건드리지 않습니다.
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

def lin(h):
    h = h.lstrip('#'); c = [int(h[i:i+2], 16) / 255.0 for i in (0, 2, 4)]
    return [((v + 0.055) / 1.055) ** 2.4 if v > 0.04045 else v / 12.92 for v in c]

# 이름: (BaseColor hex, Metallic, Roughness, Emissive hex 또는 None, Emissive 세기, Opacity 또는 None)
P = {
    # 맵
    'M_Map_Mat_White':              ('#F4F4F2', 0.0, 0.85, None, 0, None),
    'M_Map_Line_Black':             ('#1B1C1E', 0.0, 0.60, None, 0, None),
    'M_Map_Zone_0_Start_Yellow':    ('#E9D77A', 0.0, 0.80, None, 0, None),
    'M_Map_Zone_1_P1_Press_Orange': ('#E8AE82', 0.0, 0.80, None, 0, None),
    'M_Map_Zone_2_P2_Body_Green':   ('#8CC7A8', 0.0, 0.80, None, 0, None),
    'M_Map_Zone_3_P3_Paint_Purple': ('#8E7BB8', 0.0, 0.80, None, 0, None),
    'M_Map_Zone_4_P4_Assembly_Blue':('#6E93D1', 0.0, 0.80, None, 0, None),
    'M_Map_Zone_5_Inspection_Red':  ('#D48A80', 0.0, 0.80, None, 0, None),
    # 공정 설비
    'M_Station_PLA_White':          ('#F2F2F0', 0.0, 0.55, None, 0, None),
    'M_Station_LampCap':            ('#F5F5F5', 0.0, 0.30, None, 0, 0.85),
    'M_Station_PiLid_Translucent':  ('#E8EEF2', 0.0, 0.30, None, 0, 0.60),
    'M_Elec_PCB':                   ('#1F5A2E', 0.0, 0.50, None, 0, None),
    'M_Elec_RC522_Blue':            ('#1E3A8A', 0.0, 0.50, None, 0, None),
    'M_Elec_Lens':                  ('#0A0A0A', 0.0, 0.10, None, 0, None),
    # AGV (금속)
    'M_AGV_J_Body_Black':           ('#2A2D33', 0.7, 0.40, None, 0, None),
    'M_AGV_J_Dark':                 ('#3A3D42', 0.8, 0.35, None, 0, None),
    'M_AGV_J_Silver':               ('#C8CACD', 1.0, 0.25, None, 0, None),
    'M_AGV_J_Wheel_Gray':           ('#8A8F96', 0.8, 0.30, None, 0, None),
    'M_AGV_J_Wheel_Face':           ('#B5B9BE', 0.6, 0.35, None, 0, None),
    'M_AGV_J_Track_Rubber':         ('#1C1C1C', 0.0, 0.90, None, 0, None),
    'M_AGV_J_Ribbon':               ('#D9D9D9', 0.0, 0.50, None, 0, None),
    'M_AGV_J_OLED':                 ('#0A0F14', 0.0, 0.20, '#6FB7FF', 2.0, None),
    'M_AGV_Batt_green':             ('#CFEEE3', 0.0, 0.50, None, 0, None),
    'M_AGV_Batt_white':             ('#F9F9F9', 0.0, 0.50, None, 0, None),
    'M_AGV_Batt_dark':              ('#4F4F4F', 0.0, 0.60, None, 0, None),
    'M_AGV_Batt_foam':              ('#8A8A8F', 0.0, 0.90, None, 0, None),
    'M_AGV_Batt_metal':             ('#D9D9DC', 1.0, 0.30, None, 0, None),
    'M_AGV_D_Latch_Orange':         ('#F28C28', 0.0, 0.50, None, 0, None),
    # 차량
    'M_Car_Car_Gray':               ('#8C9096', 0.0, 0.70, None, 0, None),
    'M_Car_Car_Blue':               ('#1F5FD6', 0.2, 0.35, None, 0, None),
    'M_Car_Car_SUV_Cladding':       ('#1A1A1A', 0.0, 0.60, None, 0, None),
    'M_Car_D_Glass':                ('#2A3A44', 0.0, 0.10, None, 0, None),
    'M_Car_Car_Red':                ('#C81E1E', 0.0, 0.40, '#FF2A2A', 0.5, None),
}

def rebuild(mat, spec):
    base, metal, rough, emi, emi_k, opac = spec
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT if opac is not None else unreal.BlendMode.BLEND_OPAQUE)
    y = 0
    def vec(name, rgb, prop):
        nonlocal y
        n = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -400, y); y += 160
        n.set_editor_property('parameter_name', name)
        n.set_editor_property('default_value', unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        mel.connect_material_property(n, '', prop)
    def sca(name, v, prop):
        nonlocal y
        n = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -400, y); y += 100
        n.set_editor_property('parameter_name', name)
        n.set_editor_property('default_value', float(v))
        mel.connect_material_property(n, '', prop)
    vec('BaseColor', lin(base), unreal.MaterialProperty.MP_BASE_COLOR)
    sca('Metallic', metal, unreal.MaterialProperty.MP_METALLIC)
    sca('Roughness', rough, unreal.MaterialProperty.MP_ROUGHNESS)
    if emi:
        vec('EmissiveColor', [c * emi_k for c in lin(emi)], unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if opac is not None:
        sca('Opacity', opac, unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mat)

done, skipped = [], []
for path in eal.list_assets('/Game/Factory/Models', recursive=True, include_folder=False):
    if '/V1/' in path:
        continue
    name = path.split('.')[-1]
    if name not in P:
        continue
    mat = eal.load_asset(path)
    if not isinstance(mat, unreal.Material):
        skipped.append(name); continue
    rebuild(mat, P[name])
    eal.save_loaded_asset(mat)
    done.append(name)

unreal.log('FactoryTwin 메테리얼 정리: %d개 완료 -> %s' % (len(done), ', '.join(done)))
if skipped:
    unreal.log_warning('건너뜀(Material 아님): ' + ', '.join(skipped))
missing = [n for n in P if n not in done]
unreal.log('아직 프로젝트에 없는 이름(가져온 뒤 다시 실행): ' + ', '.join(missing))

from pathlib import Path
def lighting(f,sh,material,*,skinned):
    """FO4 BS130 requires matching serialized types, flags, texture slots and BGSM."""
    from pyn.niflydll import nifly
    from pyn.bgsmaterial import MaterialFile
    rel='Materials\\WFS502\\'+material+'.bgsm'
    m=MaterialFile.Open(Path('Data')/rel)
    tx=m.textures
    if m.signature!=b'BGSM' or m.version!=2:raise ValueError(rel)
    if m.environmentMapping!=bool(tx.get('EnvMap')) or m.glowmap!=bool(tx.get('Glow')):
        raise ValueError('Missing or unexpected BGSM texture in '+rel)
    if m.environmentMapping and m.glowmap:raise ValueError('Conflicting shader modes in '+rel)
    shader=sh.shader
    shader.name=rel
    p=shader.properties
    # Type 1 carries six additional bytes in BS130. Flags alone cannot allocate this material.
    p.bslspShaderType=p.Shader_Type=1 if m.environmentMapping else 2 if m.glowmap else 0
    p.Shader_Flags_1=0x80400201 | (2 if skinned else 0) | (0x80 if m.environmentMapping else 0)
    p.Shader_Flags_2=1 | (0x80 if skinned else 0) | (0x10 if m.twoSided else 0) | (0x40 if m.glowmap else 0)
    p.Spec_Str=m.specularMult
    p.Glossiness=m.smoothness
    p.Env_Map_Scale=m.environmentMappingMaskScale
    p.Emissive_Mult=m.emittanceMult
    for i in range(3):p.Emissive_Color[i]=m.emittanceColor[i] if m.emitEnabled else 0.
    p.rootMaterialNameID=nifly.addString(f._handle,tx['RootMaterialPath'].encode('ascii'))
    for k,v in zip(('wetnessSpecScale','wetnessSpecPower','wetnessMinVar','wetnessEnvmapScale','wetnessFresnelPower','wetnessMetalness'),
                   (.25,1.7,.4,2.,.75,.3) if skinned else (-1.,)*6):setattr(p,k,v)
    sh.save_shader_attributes()
    # Keep the NIF fallback populated even with an external BGSM. Use vanilla path conventions.
    for slot in ('Diffuse','Normal','Glow','EnvMap','Specular'):
        if tx.get(slot):
            path=tx[slot].replace('\\','/')
            sh.set_texture(slot,path if skinned else 'textures\\'+path.replace('/','\\'))

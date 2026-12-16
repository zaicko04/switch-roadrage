"""Exercise the actual PAL parser methods with keyword storage selected by ELF addresses."""
from pathlib import Path
import re,subprocess,tempfile,os
os.chdir(Path(__file__).resolve().parents[1])
src=Path('src/radcore/radscript.cpp').read_text()
types=Path('src/radcore/typeinfosystem.cpp').read_text()
world=Path('src/game/tWorldObject.cpp').read_text()
def method(code,tag):
    a=code.index(tag)
    return code[a:code.index('\n}',a)+2]+'\n'
keys=dict(re.findall(r'// @data 0x([A-F0-9]{8}) (g_radScriptHash\w+)',types))
labels=re.findall(r'extern "C" radKey lbl_([A-F0-9]{8});',src)
assert len(labels)==8
for version,file in [('R4','local/r5/R4.elf'),('R5','RoadRage-NX.elf')]:
    elf=Path('nx/out')/file
    if version=='R4' and not elf.exists():continue
    syms={w[2]:w[0] for l in subprocess.check_output(['nm',elf],text=True).splitlines() if len(w:=l.split())==3}
    code='#include <cstring>\n#include <cstdio>\n#include <cassert>\ntypedef unsigned radKey;\n'
    code+=method(world,'inline unsigned int HashString(')
    code+='\n'.join(re.findall(r'^unsigned int g_radScriptHash.*?;',types,re.M))+'\n'
    for a in labels:
        label='lbl_'+a
        same=syms[label]==syms[keys[a]]
        assert same==(version=='R5'),label
        code+=f'unsigned &{label}={keys[a]};\n' if same else f'unsigned {label};\n'
    code+='''
struct radScript{
 char *m_buffer,*m_current,*m_parseBuffer; unsigned m_size; int m_platformDepth,m_platformStack[8];
 bool IsToken(radKey); bool Expect(radKey,const char*); void Advance(); char* GetToken();
 int ParsePlatforms(char*,int*); bool ParseObjectHeader(char**,char**,bool*); void Tokenize();
};
'''
    for tag in ['inline radKey radScriptKey','bool radScript::IsToken','bool radScript::Expect','void radScript::Advance','char* radScript::GetToken','int radScript::ParsePlatforms','bool radScript::ParseObjectHeader','void radScript::Tokenize']:
        code+=method(src,tag)
    code+='''
int main(){
 for(int i=0;i<2;i++){
 char buf[100]; strcpy(buf,i?"with Sound named Test { }":"create Sound named Test option GCN { }");
 radScript s={buf,buf,buf,(unsigned)strlen(buf),0,{}}; s.Tokenize();
 char *name,*type; bool create;
 assert(s.ParseObjectHeader(&name,&type,&create));
 printf("%s type=%s name=%s create=%d\\n",VERSION,type,name,create);
 if(OLD){assert(!strcmp(name,"named"));continue;}
 assert(!strcmp(type,"Sound") && !strcmp(name,"Test") && create==!i);
 assert(s.m_platformStack[0]==(i?-1:8) && s.IsToken(lbl_802A9AE4));
 }
}
'''.replace('VERSION','"'+version+'"').replace('OLD',str(int(version=='R4')))
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['g++','-x','c++','-','-fsanitize=address,undefined','-no-pie','-o',d+'/test'],input=code,text=True,check=True)
        subprocess.run([d+'/test'],check=True)

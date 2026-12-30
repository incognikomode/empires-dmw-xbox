"""ownreg.py: copies the two licence entries of the user's own installation to img/own.reg (private: never publish, never print the values)"""
import winreg
o=b''
for h,w,r,n in((winreg.HKEY_LOCAL_MACHINE,r'SOFTWARE\WOW6432Node\SSSI\Empires','HKLM','Empires'),(winreg.HKEY_LOCAL_MACHINE,r'SOFTWARE\WOW6432Node\SSSI\Empires','HKLM','Empires DOMW Install'),(winreg.HKEY_CURRENT_USER,r'Software\SSSI\Empires','HKCU','GameSpy CD Key')):
    try: k=winreg.OpenKey(h,w); v,t=winreg.QueryValueEx(k,n)
    except OSError: print(n,'is not in the registry'); continue
    b=v.encode('latin1')+b'\0' if isinstance(v,str) else v.to_bytes(4,'little') if isinstance(v,int) else bytes(v); p=(r+'\\Software\\SSSI\\Empires\\'+n).encode()
    o+=len(p).to_bytes(4,'little')+p+t.to_bytes(4,'little')+len(b).to_bytes(4,'little')+b; print(n,'type',t,len(b),'bytes')
open('img/own.reg','wb').write(o)

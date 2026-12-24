import io
p=r'src\admin.js'
s=io.open(p,encoding='utf-8').read()
new=io.open(r'src\_new_group_section.js',encoding='utf-8').read()
a=s.index('function groupForm(g){')
b=s.index('function userForm(u){')
s=s[:a]+new+'\n'+s[b:]
io.open(p,'w',encoding='utf-8',newline='\n').write(s)
print('ok', len(s))

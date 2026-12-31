from PIL import Image
o=Image.new('RGB',(1792,1590))
for i in range(13):
    a=Image.open(f'shots/level{i}.png'); o.paste(a.resize((a.width//2,88),Image.BOX),(0,i*92))
o.paste(Image.open('shots/title_art.png'),(0,1200)); o.paste(Image.open('shots/map_art.png'),(520,1200)); o.save('shots/all.png')

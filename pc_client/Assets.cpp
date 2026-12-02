#include "Assets.h"
#include "Profile.h"
#include <QPixmap>
#include <QFontDatabase>
#include <QApplication>
#include "ForgeTerrain.h"
#include "PassTerrain.h"
#include "SiegeTerrain.h"
#include <QPainter>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <stdexcept>

Assets::Assets() {
    const QDir appDir(QCoreApplication::applicationDirPath());
    const QStringList candidates = {
        appDir.filePath("assets"),
        appDir.filePath("../Resources/assets"),
        QDir::current().filePath("assets"),
        QDir::current().filePath("../assets"),
        QDir::current().filePath("../../assets")
    };
    QString assetDirectory;
    for (const QString &candidate : candidates) {
        QDir directory(candidate);
        if (directory.exists("asset_manifest.json")) {
            assetDirectory = directory.absolutePath();
            break;
        }
    }
    if (assetDirectory.isEmpty())
        throw std::runtime_error("Could not find asset_manifest.json beside the app or in development asset paths");
    const QDir root(assetDirectory);
    for(auto file:{"Almendra-Bold.ttf","Alegreya-Medium.ttf","Alegreya-Bold.ttf"})
        QFontDatabase::addApplicationFont(root.filePath(QString("fonts/")+file));
    for(auto name:{"Almendra","Alegreya"})QFont::insertSubstitution(name,"Georgia");
    QApplication::setFont(QFont("Alegreya"));
    QFile file(root.filePath("asset_manifest.json"));
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error(file.errorString().toStdString());
    const auto manifest = QJsonDocument::fromJson(file.readAll()).object();
    rootDir=root;audio=manifest["audio"].toObject();
    auto load = [&](const QString &path) {
        QImage image(root.filePath(path));
        if (image.isNull()) throw std::runtime_error(("Cannot load " + root.filePath(path)).toStdString());
        return image.convertToFormat(QImage::Format_ARGB32);
    };
    for(auto v:manifest["hat_layers"].toObject()){
        QString path=v.toObject()["path"].toString();
        if(path.contains("/Male Hat/"))layers.insert(QFileInfo(path).baseName(),load(path));
    }
    auto specs = manifest["sheets"].toObject();
    const auto polish=manifest["polish_sheets"].toObject();
    for(auto it=polish.begin();it!=polish.end();++it)specs.insert(it.key(),it.value());
    for (auto it = specs.begin(); it != specs.end(); ++it) {
        auto s = it.value().toObject();
        QImage image = load(s["path"].toString());
        int w=s["frame_width"].toInt(), h=s["frame_height"].toInt();
        int rows=s["rows"].toInt(), cols=s["columns"].toInt();
        if (w<=0 || h<=0 || image.size()!=QSize(w*cols,h*rows))
            throw std::runtime_error(("Invalid grid for "+it.key()).toStdString());
        auto counts=s["frames_per_row"].toArray();
        for (int r=0; r<rows; ++r) {
            QVector<QImage> frames;
            int count=counts.isEmpty()?cols:counts.at(r).toInt();
            if (count<1 || count>cols) throw std::runtime_error("Invalid animation length");
            for (int c=0; c<count; ++c) frames.append(image.copy(c*w,r*h,w,h));
            sheets[it.key()].append(frames);
        }
    }
    for (auto key : {"p1","floor","wheat","boat","campfire_with_food"})
        if (!sheets.contains(key)) throw std::runtime_error("Missing required sheet");
    auto actions=specs["p1"].toObject()["animation_rows"].toObject();
    jump=actions["jump"].toInt(); idle=actions["idle"].toInt(); run=actions["run"].toInt();
    const QString folders[]={"Character skin colors","Male Hair","Male Clothing","Male Clothing","Male Clothing"};
    for(int c=0;c<5;++c)for(const auto &id:Profile::catalog()[c]){
        auto image=load("GandalfHardcore Character Asset Pack/"+folders[c]+"/"+id+".png");
        if(image.size()!=QSize(800,448))throw std::runtime_error(("Invalid layer "+id).toStdString());
        layers.insert(id,image);
    }
    const QString pack="GandalfHardcore FREE Platformer Assets/";
    const QStringList seasons={"Normal","Autumn","Winter"};
    const QStringList castles={"Background Castle .png","Background Castle Autumn.png","Background Castle  Winter.png"};
    for (int season=0;season<3;++season) {
        const QString bg=pack+"GandalfHardcore Background layers/"+seasons[season]+" BG/";
        for (int i=5;i>=1;--i) {
            skies[season].append(load(bg+QString("GandalfHardcore Background layers_layer %1.png").arg(i)));
            if (i==4) skies[season].append(load(bg+castles[season]));
        }
    }
    auto prop=[&](QString name){return load(pack+name+".png");};
    grass=prop("Tall Grass").copy(0,0,32,32);
    bundle=sheets["wheat"][0][7].copy(2,16,12,15);
    pine=prop("Pine Trees").copy(448,0,96,192);
    // A separate trunk occupies the upper-left corner of this atlas cell.
    for (int y=0;y<64;++y) for (int x=0;x<32;++x) pine.setPixel(x,y,0);
    largeTent=prop("Large Tent"); bench=prop("Workbench");
    angel=prop("Angel Statue"); balloon=prop("hot air balloon"); sun=prop("sun");
    const auto forge=prop("Furnace and Sawmill"), flames=prop("Torch");
    for (int col=0;col<6;++col) {
        furnace.append(forge.copy(col*64,0,64,64));
        sawmill.append(forge.copy(col*64,64,64,64));
        torch.append(flames.copy(col*32,32,32,32));
    }
    for(auto name:{"Tree1","Birch1","Weeping Willow1","Flowering Tree"})riverTrees.append(prop(name));
    willow=prop("Weeping Willow2"); birch=prop("Birch2");
    const auto decor=prop("Decor");
    rocks=decor.copy(192,272,96,48); shrub=decor.copy(0,448,64,32);
    garden=prop("Garden Decorations").copy(128,16,32,112);
    timber=prop("Other Tiles1").copy(1,193,29,7);
    static const char *const pickPixels[]={
        "16 16 6 1","  c None",". c #3c3232","h c #885331","w c #c49159",
        "i c #71818a","s c #d7e4df",
        "                ","   .......      "," ..issssss..    ",".iiiii..isss..  ",
        ".i.   .wh..iss. ","..    .wh.  .ii.","      .wh.   .i.","      .wh.    ..",
        "      .wh.      ","      .wh.      ","      .wh.      ","      .wh.      ",
        "      .wh.      ","      .wh.      ","      .hh.      ","       ..       "};
    pickaxe=QImage(pickPixels);
    // Cache the terrain once. Texture coordinates stay in world space across all slopes.
    QImage soil(64,64,QImage::Format_RGB32);
    soil.fill(QColor("#49392e"));
    QPainter texture(&soil);
    for (int i=0;i<54;++i) {
        int x=(i*37+i*i*11)%64,y=(i*23+i*i*5)%64;
        texture.fillRect(x,y,2+i%5,1+i%2,i%3?QColor("#44352c"):QColor("#564233"));
    }
    texture.end();
    auto crust=prop("Floor Tiles1").copy(32,192,32,10);
    forgeGround=QImage(Forge::width,720,QImage::Format_ARGB32_Premultiplied);
    forgeGround.fill(Qt::transparent);
    QPainter ground(&forgeGround);
    ground.fillRect(forgeGround.rect(),QBrush(soil));
    for (int x=0;x<Forge::width;++x) {
        int y=Forge::floorY(x);
        ground.setCompositionMode(QPainter::CompositionMode_Clear);
        ground.fillRect(x,0,1,y,Qt::transparent);
        ground.setCompositionMode(QPainter::CompositionMode_SourceOver);
        ground.drawImage(QRect(x,y,1,13),crust,QRect(x%32,0,1,10));
    }
    ground.end();
    snowRocks=decor.copy(288,272,96,48);
    fallenLog=prop("Pine forest sheet").copy(192,144,120,32);
    firewood=decor.copy(200,74,48,23);
    largePine=prop("Large Pine Tree");
    for (int y=0;y<largePine.height();++y) for(int x=0;x<largePine.width();++x) {
        auto c=largePine.pixelColor(x,y);if (!c.alpha()) continue;
        int v=c.value();largePine.setPixelColor(x,y,QColor(v*.71,v*.85,std::min(255,24+v),c.alpha()));
    }
    passGround=QImage(Pass::width,720,QImage::Format_ARGB32_Premultiplied);
    passGround.fill(Qt::transparent);
    auto snow=prop("Floor Tiles1").copy(32,384,32,14);
    QPainter frozen(&passGround);
    for(int x=0;x<Pass::width;++x) {
        int y=qRound(Pass::groundY(x));
        frozen.fillRect(x,y,1,720-y,QColor("#36424d"));
        frozen.drawImage(QRect(x,y,1,19),snow,QRect(x%32,0,1,14));
        for(int d=28+(x/7*17)%24;y+d<720;d+=39)
            frozen.fillRect(x,y+d,1,2,QColor("#404d57"));
    }
    frozen.end();
    cottage=prop("House Tiles").copy(0,0,224,224);
    masonry=QImage(48,24,QImage::Format_RGB32);
    masonry.fill(QColor("#242633"));
    QPainter blocks(&masonry);
    for(int row=0;row<2;++row) for(int col=-1;col<3;++col){
        int x=col*24+row*12,y=row*12;
        blocks.fillRect(x,y,23,11,(col+row)%2?QColor("#424555"):QColor("#393e4d"));
        blocks.fillRect(x+1,y,20,1,QColor("#565968"));
        blocks.fillRect(x+4,y+7,8,1,QColor("#343846"));
    }
    blocks.end();
    for(auto name:{"Tree1","Tree2","Tree3","Tree4","Birch1","Pine Trees"}){
        QImage tree=prop(name);
        if(QString(name)=="Pine Trees"){
            tree=tree.copy(0,0,96,192);
            QPainter clean(&tree); clean.setCompositionMode(QPainter::CompositionMode_Clear);
            clean.fillRect(0,0,32,64,Qt::transparent);
        }
        for(int y=0;y<tree.height();++y) for(int x=0;x<tree.width();++x){
            QColor c=tree.pixelColor(x,y);int v=qGray(c.rgb());
            tree.setPixelColor(x,y,QColor(18+v/5,25+v/4,36+v/6,c.alpha()));
        }
        siegeTrees.append(tree);
    }
    flowering=prop("Flowering Tree");bonsai=prop("Bonsai");
    crate=decor.copy(0,0,32,32);barrel=decor.copy(64,0,32,32);
    const char *const wrenchArt[]={"16 16 4 1","  c None",". c #263042","+ c #8795a4","* c #ecf4e7",
        "          ...   ","         .**.  .","        .**.  .+","        .++. .++","        .++..++.","         .+++++.","        .+++++. ","       .++....  ",
        "      .++.      ","     .++.       ","    .++.        ","   .++.         ","  .++.          "," .**.           "," .++.           ","  ..            "};
    wrench=QImage(wrenchArt);
    auto cook=prop("Cooking area");
    for(int i=0;i<cook.width()/64;++i)cooking.append(cook.copy(i*64,0,64,64));
    siegeTent=largeTent;
    for(int y=0;y<siegeTent.height();++y) for(int x=0;x<siegeTent.width();++x){
        auto c=siegeTent.pixelColor(x,y);int v=qGray(c.rgb());
        siegeTent.setPixelColor(x,y,QColor(20+v/4,18+v/5,32+v/3,c.alpha()));
    }
    siegeGround=QImage(Siege::width,720,QImage::Format_ARGB32_Premultiplied);siegeGround.fill(Qt::transparent);
    QPainter mud(&siegeGround);
    for(int x=0;x<Siege::width;++x){
        int y=qRound(Siege::groundY(x));mud.fillRect(x,y,1,720-y,QColor("#38343b"));
        mud.drawImage(QRect(x,y,1,10),crust,QRect(x%32,0,1,10));
        for(int z=14+(x/6*31)%22;y+z<720;z+=29)mud.fillRect(x,y+z,1,2,QColor("#49424a"));
    }
    mud.end();
    auto ore=prop("Ores");
    for (int i=0;i<4;++i) veins[i]=ore.copy(i%2*64,i/2*64,64,64);
    for (int n=1;n<=4;++n) birds.append(prop(QString("birds%1").arg(n)));
    cargo[0]=sheets["wheat"][0][4];
    cargo[1]=prop("Ores").copy(64,64,64,64);
    cargo[2]=prop("Alchemy Decor").copy(136,47,16,17);
    for (int i=1;i<=6;++i) clouds.append(load(pack+QString("cloud%1.png").arg(i)));
    for (auto cloud:clouds) {
        for (int y=0;y<cloud.height();++y) for (int x=0;x<cloud.width();++x) {
            QColor c=cloud.pixelColor(x,y);
            cloud.setPixelColor(x,y,QColor(c.red()*0.48,c.green()*0.53,c.blue()*0.62,c.alpha()));
        }
        stormClouds.append(cloud);
    }
    // The source tree leans right. Center crown and trunk on the same vertical axis.
    QImage upright(largePine.width(),largePine.height(),QImage::Format_ARGB32);
    upright.fill(Qt::transparent);
    QPainter branches(&upright);
    for (int y=0;y<largePine.height();++y) {
        int shift=qRound(-42.+85.*y/(largePine.height()-1));
        branches.drawImage(QRect(shift,y,largePine.width(),1),largePine,QRect(0,y,largePine.width(),1));
    }
    branches.end(); largePine=upright;

    tent=load(pack+"Small Tent.png");
    winterTent=tent;
    for (int x=0;x<tent.width();++x) {
        int ridge=tent.height();
        for (int y=0;y<tent.height();++y) {
            QColor c=tent.pixelColor(x,y); if (!c.alpha()) continue;
            ridge=std::min(ridge,y);
            int light=qGray(c.rgb());
            QColor cloth(11+light/5,23+light/4,34+light/3,c.alpha());
            if (ridge<30 && (y-ridge<1+(x/4)%3 || (y>=28 && y<30 && x%11<8)))
                cloth=y==ridge?QColor("#eef6f7"):QColor("#aec7d3");
            winterTent.setPixelColor(x,y,cloth);
        }
    }
    static const char *const axeArt[]={
        "12 15 5 1","  c None",". c #353745","h c #916145","s c #9eafb7","w c #dce7e8",
        "    ..      ","    .h....  ","    .h.sww. ","    .h.ssw..","    .h.sssw.",
        "    .h..ssw.","    .h. ... ","    .h.     ","    .h.     ","    .h.     ",
        "    .h.     ","    .h.     ","    .h.     ","    .h.     ","     ..     "};
    axe=QImage(axeArt);
    boat=sheets["boat"][0][0];
    auto r=manifest["regions"].toObject()["potion"].toObject();
    QImage bottle=load(r["path"].toString()).copy(r["x"].toInt(),r["y"].toInt(),r["width"].toInt(),r["height"].toInt());
    for (int hue : {43,185,350,105}) {
        QImage icon=bottle;
        for (int y=0;y<icon.height();++y) for (int x=0;x<icon.width();++x) {
            QColor c=icon.pixelColor(x,y);
            icon.setPixelColor(x,y,QColor::fromHsv(hue,c.saturation(),c.value(),c.alpha()));
        }
        potions.append(icon);
    }
    const QString ui="GandalfHardcore Hp bar/";
    hud=load(ui+"Hp bar.png"); red=load(ui+"red bar.png");
    blue=load(ui+"Blue bar.png"); yellow=load(ui+"yellow bar.png");
}

Assets::Grid Assets::composite(const QStringList &outfit) const{
    QPixmap sheet(800,448);sheet.fill(Qt::transparent);QPainter painter(&sheet);
    for(int category:{0,3,2,4,1})painter.drawImage(0,0,layers.value(outfit[category]));
    if(outfit.size()>5 && outfit[5]!="None")painter.drawImage(0,0,layers.value(outfit[5]));
    painter.end();const auto image=sheet.toImage();
    auto grid=sheets.value("p1");
    for(int r=0;r<grid.size();++r)for(int c=0;c<grid[r].size();++c)grid[r][c]=image.copy(c*80,r*64,80,64);
    return grid;
}
void Assets::equip(const QStringList &outfit){
    sheets["p1"]=composite(outfit);
    feet.clear();
    for (const auto &row : sheets["p1"]) {
        QVector<int> offsets;
        for (const auto &frame : row) {
            int y=frame.height()-1;
            while (y>=0) {
                bool solid=false;
                for (int x=0; x<frame.width(); ++x) solid |= qAlpha(frame.pixel(x,y))>0;
                if (solid) break;
                --y;
            }
            offsets.append(y+1);
        }
        feet.append(offsets);
    }
}

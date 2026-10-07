// workshopParser.js
function loadMetadata(){
    var metapath = home + "/.config/wallpaper-manager/metadata.json";
    var metalist = [];
    singleWorker.path = "file://" + metapath;
    var data = singleWorker.text();
    if (!data){
        console.error("no data file");
        return [];
    }
    var json = JSON.parse(data).data;
    json.forEach(function(item) {
        metalist.push(item);
    })
    return metalist;
}
function loadWallpaperEngineId() {
    var acfPath = home + "/.steam/steam/steamapps/workshop/appworkshop_431960.acf"; 
    
    // 1. Point the worker to the root acf file
    singleWorker.path = "file://" + acfPath;
    var acfContent = singleWorker.text();
    if (!acfContent) {
        console.error("Could not read workshop acf file.");
        return [];
    }
    
    // 2. Isolate the entire "WorkshopItemsInstalled" block to avoid picking up the appid or buildid
    // This looks for "WorkshopItemsInstalled" and captures everything inside its matching curly braces
    var blockRegex = /"WorkshopItemsInstalled"[\s\S]*?\{([\s\S]*?)\}\s*"(?:WorkshopItemDetails|AppWorkshop)"/i;
    var blockMatch = blockRegex.exec(acfContent);
    
    // Fallback block matcher if WorkshopItemDetails isn't right below it
    if (!blockMatch) {
        blockRegex = /"WorkshopItemsInstalled"[\s\S]*?\{([\s\S]*?)\}\s*\}/i;
        blockMatch = blockRegex.exec(acfContent);
    }
    
    if (!blockMatch) {
        console.error("Could not find WorkshopItemsInstalled block in the acf file.");
        return [];
    }
    
    var itemBlock = blockMatch[1];
    var itemIds = [];
    
    // 3. Match every single numeric ID key inside that block (e.g., "824586497" { )
    var idFinder = /"(\d+)"\s*\{/g;
    var match;
    
    while ((match = idFinder.exec(itemBlock)) !== null) {
        // match[1] contains the string group inside the parentheses (\d+)
        itemIds.push(match[1]);
    }
    
    return itemIds;
}
function parseProjectJsons(itemIds, singleWorker) {
    if (!itemIds || itemIds.length === 0) return [];
    
    var baseDir = home + "/.steam/steam/steamapps/workshop/content/431960/";
    var parsedList = [];
    itemIds.forEach(function(itemId) {
        
        var folderPath = baseDir + itemId + "/";
        
        // Point the worker to the target project.json
        singleWorker.path = "file://" + folderPath + "project.json";
        
        // C++ maps the file layout to rootObject instantly because blockLoading is true
        var data = JSON.parse(singleWorker.text());
        parsedList.push({
                "nickname": String(data.title || "Unknown Wallpaper"),
                "path": parseInt(itemId, 10),
                "preview": String(folderPath + (data.preview || "preview.gif"))
            });

    });
    
    return parsedList;
}
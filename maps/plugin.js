/*
 * rawmap versions
 * RAWMAP 1 added tiles and tile layers with version & metadata
 * RAWMAP 2 added object support (signs only)
 * RAWMAP 3 added a layer number (type) at the start of every object and
 *          support for other objects (moving platforms) as a tagged union
 */

/*
 * RAWMAP Export Plugin for Tiled
 *
 * Format:
 * RAWMAP 3
 * <width> <height> <layer_count> <tiles_per_row>
 * <tile ids, one line per tile layer>
 * <object_count>
 * then, for each object, depending on its type:
 *   sign:     <type> <src> <x> <y> <w> <h> <msg_len>
 *             <msg>
 *   platform: <type> (<ax>, <ay>) (<bx>, <by>) <speed_a_to_b> <speed_b_to_a> <moving_a_to_b>
 *
 * type = index of the object's layer in Tiled's layer order.
 * Objects with class "Platform" are written as platforms,
 * everything else is written as a sign.
 *
 * Platform custom properties: b_x, b_y, speed_a_to_b, speed_b_to_a, moving_a_to_b
 * (point A is the object's own position).
 */
var rawMapFormat = {
    name: "Raw Map (*.map)",
    extension: "map",
    write: function(map, fileName) {
        if (map.infinite)
            return "Infinite maps are not supported by this exporter.";

        if (map.tilesets.length === 0)
            return "Map contains no tileset.";
        if (map.tilesets.length > 1)
            return "Only a single tileset per map is supported.";

        var tileset = map.tilesets[0];
        var width = map.width;
        var height = map.height;
        var tilesPerRow = tileset.columnCount;

        function num(v, def) {
            return (v === undefined || v === null || isNaN(Number(v))) ? def : Number(v);
        }

        var layerCount = 0;
        for (var i = 0; i < map.layerCount; i++) {
            if (map.layerAt(i).isTileLayer)
                layerCount++;
        }

        if (layerCount === 0)
            return "Map contains no tile layers.";

        var file;
        try {
            file = new TextFile(fileName, TextFile.WriteOnly);
        } catch (e) {
            return "Could not open file for writing: " + fileName;
        }

        file.writeLine("RAWMAP 3");
        file.writeLine(width + " " + height + " " + layerCount + " " + tilesPerRow);

        // ---- tile layers ----
        for (var l = 0; l < map.layerCount; l++) {
            var layer = map.layerAt(l);
            if (!layer.isTileLayer)
                continue;

            var rowValues = [];
            for (var y = 0; y < height; y++) {
                var values = [];
                for (var x = 0; x < width; x++) {
                    var cell = layer.cellAt(x, y);
                    var id = (!cell || cell.empty) ? -1 : cell.tileId;
                    values.push(id.toString());
                }
                rowValues.push(values.join(" "));
            }
            file.writeLine(rowValues.join(" "));
        }

        // ---- collect objects, remembering their layer number ----
        var objects = [];
        for (var ol = 0; ol < map.layerCount; ol++) {
            var oLayer = map.layerAt(ol);
            if (!oLayer.isObjectLayer)
                continue;
            for (var oi = 0; oi < oLayer.objects.length; oi++)
                objects.push({ obj: oLayer.objects[oi], layer: ol });
        }

        file.writeLine(objects.length.toString());

        for (var k = 0; k < objects.length; k++) {
            var obj = objects[k].obj;
            var type = objects[k].layer;
            var cls = obj.className || obj.type; // className in Tiled 1.9+, type before

            if (cls === "Platform") {
                var ax = obj.x;
                var ay = obj.y;
                var bx = num(obj.property("b_x"), ax);
                var by = num(obj.property("b_y"), ay);
                var speedAB = num(obj.property("speed_a_to_b"), 0);
                var speedBA = num(obj.property("speed_b_to_a"), 0);
                var movingAB = obj.property("moving_a_to_b");
                movingAB = (movingAB === undefined || movingAB) ? 1 : 0;

                file.writeLine(
                    type + " " +
                    "(" + ax + ", " + ay + ") " +
                    "(" + bx + ", " + by + ") " +
                    speedAB + " " + speedBA + " " + movingAB
                );
            } else {
                var src = obj.tile ? obj.tile.id : num(obj.property("src"), 0);

                var msg = obj.property("msg");
                if (msg === undefined) msg = "";

                file.writeLine(
                    type + " " + src + " " +
                    Math.round(obj.x) + " " + Math.round(obj.y) + " " +
                    Math.round(obj.width) + " " + Math.round(obj.height) + " " +
                    msg.length
                );
                file.writeLine(msg);
            }
        }

        file.commit();
        return undefined;
    }
};

tiled.registerMapFormat("map", rawMapFormat);
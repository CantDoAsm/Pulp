/*
 * rawmap versions
 * RAWMAP 1 added tiles and tile layers with version & metadata
 * RAWMAP 2 added object support (signs only)
 * RAWMAP 3 added a kind tag and a layer number at the start of every
 *          object. Object export goes through a dispatch on the object's
 *          class: signs are exported as signs, moving platforms as
 *          platforms. More object types can be added to the dispatch
 *          table later.
 */

/*
 * RAWMAP Export Plugin for Tiled
 *
 * Format:
 * RAWMAP 3
 * <width> <height> <layer_count> <tiles_per_row>
 * <tile ids, one line per tile layer>
 * <object_count>
 * <objects...>
 *
 * Every object starts with the same prefix:
 *   <kind> <layer> <src> <x> <y> <w> <h>
 * kind  = object kind tag, picked by the dispatch table (objectExporters)
 * layer = index of the object's layer in Tiled's layer order
 * src   = tile id of the object (or its "src" property)
 *
 * The rest depends on the kind:
 *
 *   kind 0, Sign (also used when the object has no class):
 *     ... <msg_len>
 *     <msg>
 *
 *   kind 1, Platform:
 *     ... (<ax>, <ay>) (<bx>, <by>) <speed_a_to_b> <speed_b_to_a> <moving_a_to_b>
 *
 * Sign custom properties:     src (if not a tile object), msg
 * Platform custom properties: src (if not a tile object), b_x, b_y,
 *                             speed_a_to_b, speed_b_to_a, moving_a_to_b
 *                             (point A is the object's position; b_x/b_y
 *                             are world coordinates; speeds are pixels/sec)
 * Platform segments that use matching routes and speeds move together.
 *
 * Adding a new object type:
 *   1. Add an entry to objectExporters keyed by the Tiled class name:
 *      { kind: <new unique number>, write: function(file, obj, prefix) }
 *      write() must write the object's line(s), starting the first line
 *      with prefix.
 *   2. Add the same number to the loader's mapobj_t enum and a matching
 *      case to its switch.
 * An object whose class has no entry makes the export fail, so a new kind
 * of object is never silently written as the wrong thing.
 */

function num(v, def) {
    return (v === undefined || v === null || isNaN(Number(v))) ? def : Number(v);
}

var objectExporters = {
    "Sign": {
        kind: 0,
        write: function(file, obj, prefix) {
            var msg = obj.property("msg");
            if (msg === undefined) msg = "";

            file.writeLine(prefix + " " + msg.length);
            file.writeLine(msg);
        }
    },

    "Platform": {
        kind: 1,
        write: function(file, obj, prefix) {
            var ax = obj.x;
            var ay = obj.y;
            var bx = num(obj.property("b_x"), ax);
            var by = num(obj.property("b_y"), ay);
            var speedAB = num(obj.property("speed_a_to_b"), 0);
            var speedBA = num(obj.property("speed_b_to_a"), 0);
            var movingAB = obj.property("moving_a_to_b");
            movingAB = (movingAB === undefined || movingAB) ? 1 : 0;

            file.writeLine(
                prefix + " " +
                "(" + ax + ", " + ay + ") " +
                "(" + bx + ", " + by + ") " +
                speedAB + " " + speedBA + " " + movingAB
            );
        }
    }
};

// Objects with no class are treated as signs so older maps keep exporting.
function objectClassOf(obj) {
    var cls = obj.className || obj.type; // className in Tiled 1.9+, type before
    return cls ? cls : "Sign";
}

function objectPrefix(entry) {
    var obj = entry.obj;
    var src = obj.tile ? obj.tile.id : num(obj.property("src"), 0);
    return entry.exporter.kind + " " + entry.layer + " " + src + " " +
           Math.round(obj.x) + " " + Math.round(obj.y) + " " +
           Math.round(obj.width) + " " + Math.round(obj.height);
}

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

        var layerCount = 0;
        for (var i = 0; i < map.layerCount; i++) {
            if (map.layerAt(i).isTileLayer)
                layerCount++;
        }

        if (layerCount === 0)
            return "Map contains no tile layers.";

        // ---- collect objects and resolve their exporters before writing ----
        var objects = [];
        for (var ol = 0; ol < map.layerCount; ol++) {
            var oLayer = map.layerAt(ol);
            if (!oLayer.isObjectLayer)
                continue;
            for (var oi = 0; oi < oLayer.objects.length; oi++) {
                var o = oLayer.objects[oi];
                var cls = objectClassOf(o);
                if (!objectExporters.hasOwnProperty(cls))
                    return "No exporter for object class \"" + cls + "\" (layer \"" +
                           oLayer.name + "\", object id " + o.id + ").";
                objects.push({ obj: o, layer: ol, exporter: objectExporters[cls] });
            }
        }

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

        // ---- objects, dispatched by class ----
        file.writeLine(objects.length.toString());

        for (var k = 0; k < objects.length; k++)
            objects[k].exporter.write(file, objects[k].obj, objectPrefix(objects[k]));

        file.commit();
        return undefined;
    }
};

tiled.registerMapFormat("map", rawMapFormat);
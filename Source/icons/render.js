/* Render the native vector previews. Requires the installed sharp module. */
const fs = require('fs');
const path = require('path');
const sharp = require(require.resolve('sharp', {paths: [process.env.CODEX_PRIMARY_RUNTIME_NODE_MODULES || '.']}));
(async () => {
    const root = __dirname;
    const destination = path.join(root, 'previews');
    fs.mkdirSync(destination, {recursive: true});
    const sources = fs.readdirSync(root).filter(name => /-(large|small)(-mono)?\.svg$/.test(name));
    for (const name of sources) {
        const target = path.join(destination, name.replace(/\.svg$/, '.png'));
        await sharp(path.join(root, name)).png().toFile(target);
        const metadata = await sharp(target).metadata();
        const small = /-small/.test(name);
        if (metadata.width !== (small ? 15 : 48) || metadata.height !== (small ? 15 : 30) || !metadata.hasAlpha) {
            throw new Error(`Incorrect size or missing transparency: ${name}`);
        }
        const {data, info} = await sharp(target).ensureAlpha().raw().toBuffer({resolveWithObject: true});
        let transparent = 0;
        let visible = 0;
        for (let offset = 3; offset < data.length; offset += info.channels) {
            if (data[offset] === 0) transparent++;
            if (data[offset] !== 0) visible++;
        }
        if (!transparent || !visible) throw new Error(`Missing transparent margin or artwork: ${name}`);
    }
    if (sources.length !== 160) throw new Error(`Expected 160 icon variants, found ${sources.length}`);
    console.log(`Rendered and checked ${sources.length} transparent PNG previews.`);
})().catch(error => {console.error(error); process.exit(1);});

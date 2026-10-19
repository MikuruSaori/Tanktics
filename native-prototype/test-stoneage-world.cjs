'use strict';
const assert=require('assert');
const {prepare}=require('./prepare-world.cjs');

const stone=prepare({level:'L:0',write:false,quiet:true});
assert.equal(stone.report.level,'L:0');
assert.equal(stone.report.era,'STON');
assert.deepEqual([stone.t.outer,stone.t.inner],[127,127]);
assert.deepEqual([stone.report.width,stone.report.height],[6192,3330]);
assert.deepEqual([stone.report.camera.startX,stone.report.camera.startY],[2844,1425]);
assert.equal(stone.report.cells,126*126);
assert.equal(stone.report.imageSha256,'03763301067270b210976bf0ab852dfb977d3ed9d9f1777ff5fc9ba9237f1800');
assert.equal(stone.waterAsset,null);

const training=prepare({write:false,quiet:true});
assert.equal(training.report.level,'L:24');
assert.equal(training.report.imageSha256,'1dd481c6f4f291e0288144bef96ff13f62f85a4a9dcebef5e85cf0b331156630');
assert(training.waterAsset);
console.log('Stone Age 1 original-terrain preparation and Training compatibility passed');

-- 010: dos areas completas, Mercado y Cafeteria

-- Area del producto. La columna area (009) sigue separando lo que se vende de los insumos.
ALTER TABLE products ADD COLUMN shelf TEXT NOT NULL DEFAULT 'market' CHECK (shelf IN ('market','cafe'));
UPDATE products SET shelf = 'cafe' WHERE kind = 'prepared' OR area = 'kitchen';

-- barcode es UNIQUE: el producto de cafeteria guarda su codigo aparte (unico en su area).
ALTER TABLE products ADD COLUMN cafe_barcode TEXT;
CREATE UNIQUE INDEX ux_products_cafe_barcode ON products(cafe_barcode);
UPDATE products SET cafe_barcode = barcode, barcode = NULL WHERE shelf = 'cafe' AND barcode IS NOT NULL;

-- El mismo producto en la otra area (se anota en las dos filas).
ALTER TABLE products ADD COLUMN twin_id INTEGER REFERENCES products(id);

-- Area de cada linea vendida (foto al vender).
ALTER TABLE sale_items ADD COLUMN shelf TEXT NOT NULL DEFAULT 'market' CHECK (shelf IN ('market','cafe'));
UPDATE sale_items SET shelf = 'cafe' WHERE prepared = 1;

-- Area que atiende un cajero (NULL = las dos).
ALTER TABLE users ADD COLUMN shelf TEXT CHECK (shelf IS NULL OR shelf IN ('market','cafe'));

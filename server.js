const express = require('express');
const path = require('path');

const app = express();
const PORT = process.env.PORT || 5963;

app.use(express.static(path.join(__dirname, 'public')));

app.get('/', (req, res) => {
  res.sendFile(path.join(__dirname, 'public', 'index.html'));
});

if (require.main === module) {
  app.listen(PORT, '0.0.0.0', () => {
    console.log(`Ricochet is live at http://localhost:${PORT}`);
  });
}

module.exports = app;

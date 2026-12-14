function doGet(e) {
  return handleRequest(e);
}

function doPost(e) {
  return handleRequest(e);
}

function handleRequest(e) {
  try {
    var sheet = SpreadsheetApp.getActiveSpreadsheet().getActiveSheet();
    var data = {};

    // Gelen JSON verisini veya URL parametresini oku
    if (e && e.postData && e.postData.contents) {
      data = JSON.parse(e.postData.contents);
    } else if (e && e.parameter) {
      data = e.parameter;
    }

    // Tablo tamamen boşsa ilk satıra başlıkları yaz
    if (sheet.getLastRow() === 0) {
      var header = ["Tarih", "Kullanici"];
      if (data.veriler && data.veriler.length > 0) {
        for (var i = 0; i < data.veriler.length; i++) {
          header.push(data.veriler[i].ad);
        }
      }
      sheet.appendRow(header);
    }

    // Satır verisini oluştur ve ekle
    var row = [data.tarih || "Tarih Yok", data.kullanici || "Bilinmiyor"];
    if (data.veriler && data.veriler.length > 0) {
      for (var j = 0; j < data.veriler.length; j++) {
        row.push(data.veriler[j].deger);
      }
    }

    sheet.appendRow(row);

    return ContentService.createTextOutput(JSON.stringify({"status": "success"}))
                         .setMimeType(ContentService.MimeType.JSON);
  } 
  catch(err) {
    return ContentService.createTextOutput(JSON.stringify({"status": "error", "message": err.toString()}))
                         .setMimeType(ContentService.MimeType.JSON);
  }
}
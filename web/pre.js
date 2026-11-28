// Roda antes do main(): monta /save no IndexedDB do browser para o hiscore.dat e o
// settings.dat sobreviverem a um recarregamento da pagina. O main so comeca depois que
// os arquivos salvos foram lidos (addRunDependency / removeRunDependency).
Module.preRun = Module.preRun || [];
Module.preRun.push(function () {
  FS.mkdir('/save');
  FS.mount(IDBFS, {}, '/save');
  addRunDependency('save');
  FS.syncfs(true, function (err) {
    if (err) console.warn('[save]', err);
    removeRunDependency('save');
  });
});

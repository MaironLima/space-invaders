# Testes unitários

Os testes usam o **Microsoft C++ Unit Test Framework** (`CppUnitTest.h`), que já vem com o componente
*Desenvolvimento para desktop com C++* do Visual Studio. O projeto fica em [`SpaceInvaders.Tests/`](../SpaceInvaders.Tests)
e já está na solução (`SpaceInvaders.slnx`).

## Como configurar (uma vez)

1. Abra `SpaceInvaders.slnx` no Visual Studio 2026.
2. O projeto de testes procura o raylib (pacote `raylib-5.5_win64_msvc16`) na variável `RAYLIB_DIR`. Se ela não existir,
   usa `C:\raylib-5.5_win64_msvc16`. Para usar outro caminho, defina a variável de ambiente e reinicie o Visual Studio:

   ```powershell
   setx RAYLIB_DIR "C:\caminho\para\raylib-5.5_win64_msvc16"
   ```

3. Na barra de menus, escolha **Teste → Gerenciador de Testes** (*Test Explorer*) e compile a solução na plataforma **x64**.
   Os testes aparecem agrupados por classe.
4. **Executar Tudo** (`Ctrl+R, A`).

O projeto de testes é uma DLL que compila junto os `.cpp` do jogo que **não dependem de janela** (`Player`, `Shield`, `Bullet`,
`Enemy`, `EnemyFactory`, `EnemyManager`, `Particle`, `Spritegen`, `SoundManager`, `Gfx` e `Storage`). `Game.cpp` e a `main` ficam de fora.
O raylib é linkado estaticamente, então não há DLL para copiar.

## O que é testado

| Arquivo | Classe testada | O que verifica |
|---|---|---|
| `ExceptionsTests.cpp` | hierarquia de exceções | herança (`InvalidDataException` → `PersistenceException` → `GameException`), caminho/mensagem guardados |
| `StorageTests.cpp` | `Storage` | leitura/gravação de `hiscore.dat` e `settings.dat`, arquivo inexistente, conteúdo inválido, valores fora da faixa, diretório inexistente |
| `PlayerTests.cpp` | `Player` | estado inicial, pontuação, vidas, dano (`Damaged`/`Ignored`/`Dead`), invulnerabilidade, escudo, power-ups, uso pela interface `Damageable` |
| `ShieldTests.cpp` | `Shield`, `ShieldManager` | blocos com vida cheia, acerto, destruição em 3 tiros, `reset()`, `Damageable` (`takeDamage`, `isHitBy`, `isAlive`) |
| `BulletTests.cpp` | `BulletManager` | tiro simples/triplo/inimigo, movimento, remoção fora da tela e de balas mortas |
| `EnemyManagerTests.cpp` | `EnemyManager` | formação inicial, reinício por onda, formação desce até o chão; consistência das constantes de pontuação |
| `EnemyHierarchyTests.cpp` | `EnemyFactory`, `Enemy` e subclasses, `UFO` | quantidade e tipo por linha, subclasse certa por `EnemyType`, tipo inválido, pontuação/vida/cor por subclasse, dano e morte, polimorfismo via `Damageable`, tiros do `Drone` e do `Elite`, movimento do `UFO` |

### Tratamento de exceções nos testes

Os testes de `Storage` conferem o comportamento definido para cada falha:

| Situação | Resultado |
|---|---|
| arquivo não existe (primeira execução) | valor padrão (0 ponto / volume 80), **sem** exceção |
| arquivo vazio, não numérico ou fora da faixa | `InvalidDataException` |
| não consegue abrir/gravar o arquivo | `PersistenceException` |
| argumento inválido ao gravar (pontuação negativa, volume fora de 0–100) | `std::invalid_argument` |

O `Game` captura `GameException` ao carregar e usa o valor padrão (registrando a falha no `std::cerr`), então um arquivo corrompido não derruba o jogo.

## Pendências

- Quando o ranking existir, testar a (de)serialização JSON do `ScoreEntry` e o `RankingClient` com uma resposta de rede simulada.
- Os testes de `Player`/`Shield`/`Bullet`/`Enemy`/`EnemyManager` usam os tipos da camada `gfx` (`Gfx.h`), que não inclui o `raylib.h`;
  só o link precisa do `raylib.lib`.
- Em Linux/macOS o Microsoft C++ Unit Test Framework não existe: os testes rodam no Visual Studio (Windows). O jogo em si compila nas três plataformas com CMake.

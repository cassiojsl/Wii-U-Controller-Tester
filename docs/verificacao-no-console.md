# Roteiro de verificação no Wii U

Marque cada item. Se algo não bater, anote o que apareceu (de preferência com uma foto da tela).
Itens com **[doc]** já foram conferidos contra a documentação do SDK; os outros só valem depois do teste no console.

## 1. App e sistema
- [ ] Abre pelo menu do Aroma, mostra o nome "Wii U Controller Tester" e a tela aparece no GamePad e na TV.
- [ ] Segurar HOME por 3 s fecha o app e volta ao menu sem travar (repita em duas abas).
- [ ] Um toque rápido no HOME não abre o Menu HOME do Wii U.
- [ ] Música liga sozinha e o botão Music a desliga; o "blip" ao trocar de aba é baixo.

## 2. GamePad
- [ ] Cada botão acende no lugar certo, inclusive ZL/ZR/L/R na vista de cima, TV e HOME.
- [ ] Analógicos: com o analógico parado, a bolinha fica no centro; ao girar, a "Redondeza" sobe e fecha a volta.
- [ ] Giroscópio **[doc: 1,0 = 360°/s]**: gire o GamePad devagar; o cubo gira para o mesmo lado? Anote se algum eixo está invertido (X, Y ou Z).
- [ ] Acelerômetro: parado na mesa, o valor total fica perto de 1 g.
- [ ] Magnetômetro: os números mudam ao girar o controle (a unidade é desconhecida).
- [ ] Toque: passe a caneta pela tela toda; a cobertura chega perto de 100% e o traço é contínuo.
- [ ] Câmera: a imagem aparece com cores normais (rosto sem tom azul ou vermelho) e desliga ao sair da aba.
- [ ] Microfone: a barra mexe ao falar.
- [ ] Volume e fone: o controle deslizante vai de perto de 0 a perto de 255; o fone é detectado ao ligar.
- [ ] Bateria: o nível bate com o ícone do Menu HOME (de 0 a 5) e mostra "Carregando" com o cabo ligado.
- [ ] Vibração: Curta, Longa e Pulsar vibram; se não vibrar, confira Configurações do Sistema > GamePad.
- [ ] Teste de tela: as 7 cores aparecem sem pixels mortos; B sai.
- [ ] LED do HOME: algum dos dois padrões acende ou pisca.
- [ ] Barra de sensores do GamePad liga ao apontar um Wii Remote.
- [ ] Aba Dados: firmware, placa e chip do GamePad aparecem (anote os números).

## 3. Wii Remote e Nunchuk
- [ ] Todos os botões acendem, inclusive o B (gatilho) e 1/2.
- [ ] Ponteiro IR **[sensor bar ou GamePad ligado]**: o ponto segue para onde você aponta.
- [ ] Acelerômetro: o cubo inclina junto com o controle.
- [ ] Com MotionPlus: o giro **[doc: 1,0 = 360°/s]** acompanha o movimento; sem ele, aparece "só inclinação".
- [ ] Nunchuk: analógico e botões C/Z respondem; o cubo do Nunchuk só inclina.
- [ ] LEDs 1 a 4 ligam e desligam e voltam ao normal ao sair da aba.
- [ ] Alto-falante: o bipe sai limpo e para ao apertar Parar.
- [ ] Vibração e bateria (de 0 a 4).

## 4. Pro Controller e Classic Controller
- [ ] Botões e analógicos acendem no lugar certo.
- [ ] Classic: os gatilhos analógicos L e R vão de 0,00 a 1,00.
- [ ] Pro: vibração, LEDs e bateria (de 0 a 4).

## 5. GameCube (adaptador USB, quando houver um controle)
- [ ] O adaptador é reconhecido e o controle aparece na porta certa (o app aceita o identificador USB nas duas ordens de bytes).
- [ ] Parado, os analógicos ficam perto do centro (centro e alcance são suposições: 128 e ±100).
- [ ] Gatilhos L/R: o valor vai de perto de 0 a perto de 255 e o clique do fundo acende.
- [ ] Vibração (só com o cabo cinza ligado).

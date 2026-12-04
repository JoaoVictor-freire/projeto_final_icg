# GLAD

Arquivos gerados pelo [glad](https://github.com/Dav1dde/glad) 2.0.8 para OpenGL 3.3 Core, sem extensões. Não edite à mão.

Para gerar de novo (precisa de Python 3):

```sh
python3 -m venv glad-venv
glad-venv/bin/pip install glad2==2.0.8
glad-venv/bin/glad --api gl:core=3.3 --extensions '' --reproducible --out-path external/glad c
```

`--reproducible` usa as especificações que vêm dentro do pacote, em vez de baixar a versão mais nova da Khronos, então o resultado é sempre o mesmo.

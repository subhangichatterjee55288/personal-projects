from nextest_graph import *
from nextest_nodes import *

ctx = GraphContext()

ctx.set(
    "functions",
    [
        {
            "name": "ecall_trigger",
            "body": """
            if(speed > 50)
            {
                doSomething();
            }
            """
        }
    ]
)

g = GraphRunner()

g.add(ComplexityNode())
g.add(ASILNode())

g.run(ctx)

print(ctx.get("complexity"))
print(ctx.get("asil"))
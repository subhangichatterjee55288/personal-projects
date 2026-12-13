class GraphContext:

    def __init__(self):
        self.data = {}

    def set(self, key, value):
        self.data[key] = value

    def get(self, key, default=None):
        return self.data.get(key, default)


class Node:

    name = "base"

    def run(self, context):
        raise NotImplementedError


class GraphRunner:

    def __init__(self):
        self.nodes = []

    def add(self, node):
        self.nodes.append(node)

    def run(self, context):

        for node in self.nodes:

            print(f"[GRAPH] {node.name}")

            node.run(context)

        return context